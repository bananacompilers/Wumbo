/* Teste da tabela de símbolos com asserts para validar comportamento. */
#include <stdio.h>
#include <assert.h>
#include "../symtab.h"

static void test_global_var(void) {
    int off_x = insert_var("x", TYPE_INT);
    assert(off_x == 0); /* primeira variável global deve iniciar em 0 */
    int redecl = insert_var("x", TYPE_INT);
    assert(redecl == -1); /* redeclaração no mesmo escopo deve falhar */
}

static void test_function_and_scope(void) {
    int r = insert_func("foo", TYPE_INT);
    assert(r == 0);
    /* escopo da função */
    enter_scope("foo");
    int off_a = insert_param("a", TYPE_INT);
    assert(off_a == 0);
    int off_b = insert_var("b", TYPE_FLOAT);
    assert(off_b == 4); /* após a (4 bytes), b começa em 4 */
    /* redeclaração no mesmo escopo */
    int redecl_a = insert_var("a", TYPE_INT);
    assert(redecl_a == -1);
    /* sombra de variável global x dentro da função */
    int off_x_local = insert_var("x", TYPE_INT);
    assert(off_x_local == 12); /* a=0(4) b=4(8) => next_offset =12 */
    Symbol *lookup_x_inner = lookup("x");
    assert(lookup_x_inner && lookup_x_inner->offset == 12);
    /* imprime estado para inspeção manual */
    printf("\n[Escopos dentro de foo]\n");
    symtab_print_all();
    exit_scope();
    /* após sair, lookup("x") deve voltar a ver o global offset 0 */
    Symbol *lookup_x_global = lookup("x");
    assert(lookup_x_global && lookup_x_global->offset == 0);
    printf("\n[Escopos apos sair de foo]\n");
    symtab_print_all();
}

int main(void) {
    symtab_init();
    test_global_var();
    test_function_and_scope();
    symtab_free();
    printf("\nTodos os testes de symtab passaram com sucesso.\n");
    return 0;
}
