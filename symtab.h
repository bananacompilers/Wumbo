
#ifndef SYMTAB_H
#define SYMTAB_H

#include <stddef.h>

/* Tipos básicos suportados pela linguagem */
typedef enum {
	TYPE_INT,
	TYPE_FLOAT,
	TYPE_CHAR,
	TYPE_UNKNOWN
} Type;

typedef enum {
	KIND_VAR,
	KIND_FUNC
} Kind;

/* Entrada na tabela de símbolos (variável ou função) */
typedef struct Symbol {
	char *name;           /* nome do símbolo */
	Kind kind;            /* variável ou função */
	Type type;            /* tipo (retorno para função / tipo da var) */
	int size;             /* tamanho em bytes */
	int offset;           /* offset dentro do frame/segmento */
	/* campos específicos para função */
	int param_count;      /* número de parâmetros (se for função) */
	int frame_size;       /* tamanho total do frame (locals) */

	struct Symbol *next;  /* ponteiro para próximo na lista do escopo */
} Symbol;

/* Escopo (stack de escopos) */
typedef struct Scope {
	char *name;           /* nome do escopo (opcional) */
	Symbol *symbols;      /* lista encadeada de símbolos neste escopo */
	int next_offset;      /* próximo offset livre neste escopo (bytes) */
	struct Scope *parent; /* escopo pai */
	int level;            /* profundidade (0 = global) */
} Scope;

/* API pública da tabela de símbolos / memória */
void symtab_init(void);
void symtab_free(void);

/* controle de escopo */
void enter_scope(const char *name);
void exit_scope(void);

/* inserções e consultas */
/* retorna offset (>=0) em caso de variável inserida, ou -1 em erro */
int insert_var(const char *name, Type type);
/* insere parâmetro (são tratados como variáveis no escopo da função) */
int insert_param(const char *name, Type type);
/* insere função; devolve 0 sucesso, -1 erro (ex.: re-def) */
int insert_func(const char *name, Type return_type);

/* procura por símbolo, procurando em escopos ascendentes */
Symbol *lookup(const char *name);

/* utilitários para depuração */
void symtab_print_current(void);
void symtab_print_all(void);

/* mapeamento de tamanho por tipo */
int sizeof_type(Type t);

#endif /* SYMTAB_H */
