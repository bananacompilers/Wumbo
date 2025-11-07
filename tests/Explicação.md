# Explicação: Estrutura de Memória para Variáveis e Funções

## Visão Geral

Esta implementação fornece uma **tabela de símbolos** (symbol table) que gerencia variáveis e funções durante a compilação, calculando automaticamente os **offsets de memória** (deslocamentos) para cada símbolo declarado.

A estrutura permite:
- Rastrear variáveis globais e locais
- Gerenciar escopos aninhados (global, função, blocos internos)
- Calcular o layout de memória (onde cada variável será armazenada)
- Detectar redeclarações e fazer lookup de símbolos

---

## Arquitetura

### 1. **Tipos de Dados** (`symtab.h`)

#### Enum `Type` - Tipos suportados
```c
typedef enum {
    TYPE_INT,     // inteiro (4 bytes)
    TYPE_FLOAT,   // float (8 bytes)
    TYPE_CHAR     // char (1 byte)
} Type;
```

#### Enum `Kind` - Categoria do símbolo
```c
typedef enum {
    KIND_VAR,     // variável (global, local, parâmetro)
    KIND_FUNC     // função
} Kind;
```

---

### 2. **Estrutura `Symbol`** - Entrada na tabela

Cada variável ou função declarada cria um `Symbol`:

```c
typedef struct Symbol {
    char *name;           // nome do identificador (ex: "x", "foo")
    Kind kind;            // VAR ou FUNC
    Type type;            // tipo de dado
    int size;             // tamanho em bytes (calculado automaticamente)
    int offset;           // posição relativa na memória (em bytes)
    
    // Campos específicos para funções:
    int param_count;      // número de parâmetros
    int frame_size;       // tamanho total do frame da função
    
    struct Symbol *next;  // ponteiro para próximo símbolo (lista encadeada)
} Symbol;
```

#### Exemplo de Symbol:
```
name = "x"
kind = KIND_VAR
type = TYPE_INT
size = 4 bytes
offset = 0  (primeiro símbolo no escopo)
```

---

### 3. **Estrutura `Scope`** - Gerenciamento de Escopos

Cada escopo (global, função, bloco) é representado por:

```c
typedef struct Scope {
    char *name;              // nome do escopo (ex: "foo", "<global>")
    Symbol *symbols;         // lista de símbolos declarados neste escopo
    int next_offset;         // próximo offset livre (em bytes)
    struct Scope *parent;    // escopo pai (para lookup em cadeia)
    int level;               // profundidade (0=global, 1=função, 2=bloco...)
} Scope;
```

#### Pilha de Escopos:
```
┌─────────────────────┐
│  Scope: "foo"       │  (level=1, next_offset=16)
│  Símbolos:          │
│    - x (local)      │
│    - b (local)      │
│    - a (param)      │
├─────────────────────┤
│  Scope: "<global>"  │  (level=0, next_offset=4)
│  Símbolos:          │
│    - foo (func)     │
│    - x (global)     │
└─────────────────────┘
```

---

## Como Funciona a Alocação de Memória

### 1. **Cálculo de Tamanho** (`sizeof_type`)

Cada tipo tem um tamanho fixo:
```c
int sizeof_type(Type t) {
    switch (t) {
        case TYPE_INT:   return 4;  // 4 bytes
        case TYPE_FLOAT: return 8;  // 8 bytes (double precision)
        case TYPE_CHAR:  return 1;  // 1 byte
        default:         return 0;
    }
}
```

### 2. **Inserção de Variável** (`insert_var`)

Quando você declara uma variável:
```c
int x;  // no código fonte
```

Internamente ocorre:
```c
int insert_var("x", TYPE_INT) {
    // 1. Verifica se já existe no escopo atual
    if (find_in_scope(current_scope, "x")) return -1;
    
    // 2. Cria novo símbolo
    Symbol *sym = malloc(sizeof(Symbol));
    sym->name = "x";
    sym->kind = KIND_VAR;
    sym->type = TYPE_INT;
    sym->size = 4;  // sizeof_type(TYPE_INT)
    sym->offset = current_scope->next_offset;  // ex: 0
    
    // 3. Adiciona à lista do escopo
    sym->next = current_scope->symbols;
    current_scope->symbols = sym;
    
    // 4. Avança o próximo offset
    current_scope->next_offset += 4;  // agora = 4
    
    return sym->offset;  // retorna 0
}
```

### 3. **Exemplo Passo a Passo**

#### Código fonte:
```
begin
    int x;           // variável global
    float y;         // variável global
    
    function foo:
        int a;       // parâmetro/variável local
        float b;     // variável local
    end
end
```

#### Execução:

**Escopo Global:**
```
1. insert_var("x", TYPE_INT)
   → offset = 0, size = 4
   → next_offset = 4

2. insert_var("y", TYPE_FLOAT)
   → offset = 4, size = 8
   → next_offset = 12
```

**Memória Global:**
```
Byte:  0    1    2    3    4    5    6    7    8    9   10   11
      [----x (int)----][----------y (float)-------------]
```

**Escopo da Função `foo`:**
```
1. insert_func("foo", TYPE_INT)
   → registrada no escopo global

2. enter_scope("foo")
   → cria novo escopo, next_offset = 0

3. insert_param("a", TYPE_INT)
   → offset = 0, size = 4
   → next_offset = 4

4. insert_var("b", TYPE_FLOAT)
   → offset = 4, size = 8
   → next_offset = 12
```

**Frame da Função `foo`:**
```
Byte:  0    1    2    3    4    5    6    7    8    9   10   11
      [----a (int)----][----------b (float)-------------]
```

---

## API Pública

### Inicialização e Limpeza
```c
void symtab_init(void);   // cria escopo global
void symtab_free(void);   // libera toda memória
```

### Gerenciamento de Escopos
```c
void enter_scope(const char *name);  // entra em novo escopo (função/bloco)
void exit_scope(void);               // sai do escopo atual
```

### Inserção de Símbolos
```c
// Retorna offset (>=0) em sucesso, -1 em erro (redeclaração)
int insert_var(const char *name, Type type);

// Insere parâmetro (tratado como variável no escopo da função)
int insert_param(const char *name, Type type);

// Insere função no escopo global; retorna 0 sucesso, -1 erro
int insert_func(const char *name, Type return_type);
```

### Consulta
```c
// Procura símbolo em escopos ascendentes (lookup em cadeia)
Symbol *lookup(const char *name);
```

### Debug
```c
void symtab_print_current(void);  // imprime escopo atual
void symtab_print_all(void);      // imprime toda pilha de escopos
```

---

## Recursos Implementados

### ✅ 1. **Detecção de Redeclaração**
```c
int x;
int x;  // ERRO: redeclaração no mesmo escopo
```
A função `insert_var` retorna `-1` se o símbolo já existe.

### ✅ 2. **Shadowing (Sombreamento)**
```c
int x = 10;  // global

function foo:
    int x = 5;  // local, "sombra" a global
    // lookup("x") aqui retorna a local (offset diferente)
end

// fora da função, lookup("x") retorna a global
```

### ✅ 3. **Lookup em Cadeia**
A função `lookup` procura primeiro no escopo atual, depois no pai, depois no avô, etc.:
```c
Symbol *lookup(const char *name) {
    for (Scope *s = current_scope; s != NULL; s = s->parent) {
        Symbol *found = find_in_scope(s, name);
        if (found) return found;
    }
    return NULL;  // não encontrado
}
```

### ✅ 4. **Cálculo Automático de Offsets**
Você não precisa calcular manualmente; o sistema faz:
```c
int off_x = insert_var("x", TYPE_INT);    // retorna 0
int off_y = insert_var("y", TYPE_FLOAT);  // retorna 4
int off_z = insert_var("z", TYPE_CHAR);   // retorna 12
```

---

## Testes de Validação

O arquivo `symtab_test.c` valida automaticamente:

### Teste 1: Variável Global
```c
int off_x = insert_var("x", TYPE_INT);
assert(off_x == 0);  // primeira variável começa em 0

int redecl = insert_var("x", TYPE_INT);
assert(redecl == -1);  // redeclaração falha
```

### Teste 2: Função e Escopo
```c
insert_func("foo", TYPE_INT);
enter_scope("foo");

int off_a = insert_param("a", TYPE_INT);
assert(off_a == 0);

int off_b = insert_var("b", TYPE_FLOAT);
assert(off_b == 4);  // depois de a (4 bytes)
```

### Teste 3: Shadowing
```c
// global:
insert_var("x", TYPE_INT);  // offset 0

enter_scope("foo");
int off_x_local = insert_var("x", TYPE_INT);  // offset 12 (depois de a e b)
assert(off_x_local == 12);

Symbol *sym_inner = lookup("x");
assert(sym_inner->offset == 12);  // encontra a local

exit_scope();

Symbol *sym_outer = lookup("x");
assert(sym_outer->offset == 0);  // volta a encontrar a global
```

---

## Uso Prático

### Exemplo Completo
```c
#include "symtab.h"

int main() {
    symtab_init();
    
    // Declarar variáveis globais
    insert_var("counter", TYPE_INT);
    insert_var("pi", TYPE_FLOAT);
    
    // Declarar função
    insert_func("calcular", TYPE_INT);
    enter_scope("calcular");
    
    // Parâmetros da função
    insert_param("n", TYPE_INT);
    insert_param("factor", TYPE_FLOAT);
    
    // Variáveis locais
    insert_var("result", TYPE_INT);
    insert_var("temp", TYPE_FLOAT);
    
    // Consultar símbolo
    Symbol *s = lookup("n");
    if (s) {
        printf("Símbolo 'n' encontrado:\n");
        printf("  tipo: %d\n", s->type);
        printf("  offset: %d\n", s->offset);
    }
    
    exit_scope();
    symtab_free();
    return 0;
}
```

### Compilar e Executar
```powershell
gcc -std=c11 -I. tests\symtab_test.c symtab.c -o tests\symtab_test.exe
tests\symtab_test.exe
```

---

## Estrutura de Memória Visual

### Exemplo Final: Programa Completo

```
begin
    int x;        // global offset 0
    float y;      // global offset 4
    
    function foo:
        int a;    // local offset 0 (relativo ao frame de foo)
        float b;  // local offset 4
    end
    
    function bar:
        char c;   // local offset 0 (relativo ao frame de bar)
        int d;    // local offset 1
    end
end
```

### Layout de Memória:

**Segmento Global:**
```
┌────────────────────────────────────────┐
│ Offset │ Tamanho │ Nome │ Tipo        │
├────────┼─────────┼──────┼─────────────┤
│   0    │    4    │  x   │ TYPE_INT    │
│   4    │    8    │  y   │ TYPE_FLOAT  │
│  12    │    0    │ foo  │ FUNC (ref)  │
│  12    │    0    │ bar  │ FUNC (ref)  │
└────────────────────────────────────────┘
```

**Frame da Função `foo`:**
```
┌────────────────────────────────────────┐
│ Offset │ Tamanho │ Nome │ Tipo        │
├────────┼─────────┼──────┼─────────────┤
│   0    │    4    │  a   │ TYPE_INT    │
│   4    │    8    │  b   │ TYPE_FLOAT  │
└────────────────────────────────────────┘
Total: 12 bytes (frame_size = 12)
```

**Frame da Função `bar`:**
```
┌────────────────────────────────────────┐
│ Offset │ Tamanho │ Nome │ Tipo        │
├────────┼─────────┼──────┼─────────────┤
│   0    │    1    │  c   │ TYPE_CHAR   │
│   1    │    4    │  d   │ TYPE_INT    │
└────────────────────────────────────────┘
Total: 5 bytes (frame_size = 5)
```
