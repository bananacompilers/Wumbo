
#include "symtab.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Estado global da tabela de símbolos: pilha de escopos */
static Scope *current_scope = NULL;

/* helper: strdup (portable) */
static char *strdup_local(const char *s) {
	if (!s) return NULL;
	size_t n = strlen(s) + 1;
	char *d = malloc(n);
	if (d) memcpy(d, s, n);
	return d;
}

int sizeof_type(Type t) {
	switch (t) {
		case TYPE_INT: return 4;
		case TYPE_FLOAT: return 8;
		case TYPE_CHAR: return 1;
		default: return 0;
	}
}

void symtab_init(void) {
	/* cria escopo global */
	if (current_scope) return;
	current_scope = malloc(sizeof(Scope));
	current_scope->name = strdup_local("<global>");
	current_scope->symbols = NULL;
	current_scope->next_offset = 0;
	current_scope->parent = NULL;
	current_scope->level = 0;
}

static void free_symbols(Symbol *s) {
	while (s) {
		Symbol *n = s->next;
		free(s->name);
		free(s);
		s = n;
	}
}

void symtab_free(void) {
	while (current_scope) {
		Scope *p = current_scope->parent;
		free(current_scope->name);
		free_symbols(current_scope->symbols);
		free(current_scope);
		current_scope = p;
	}
}

void enter_scope(const char *name) {
	Scope *s = malloc(sizeof(Scope));
	s->name = strdup_local(name ? name : "<anon>");
	s->symbols = NULL;
	s->next_offset = 0;
	s->parent = current_scope;
	s->level = current_scope ? current_scope->level + 1 : 0;
	current_scope = s;
}

void exit_scope(void) {
	if (!current_scope) return;
	Scope *p = current_scope->parent;
	free(current_scope->name);
	free_symbols(current_scope->symbols);
	free(current_scope);
	current_scope = p;
}

static Symbol *find_in_scope(Scope *s, const char *name) {
	for (Symbol *sym = s->symbols; sym; sym = sym->next) {
		if (strcmp(sym->name, name) == 0) return sym;
	}
	return NULL;
}

Symbol *lookup(const char *name) {
	for (Scope *s = current_scope; s != NULL; s = s->parent) {
		Symbol *found = find_in_scope(s, name);
		if (found) return found;
	}
	return NULL;
}

int insert_var(const char *name, Type type) {
	if (!current_scope) symtab_init();
	if (find_in_scope(current_scope, name)) return -1; /* redeclaração no mesmo escopo */
	Symbol *sym = malloc(sizeof(Symbol));
	sym->name = strdup_local(name);
	sym->kind = KIND_VAR;
	sym->type = type;
	sym->size = sizeof_type(type);
	sym->offset = current_scope->next_offset;
	sym->param_count = 0;
	sym->frame_size = 0;
	sym->next = current_scope->symbols;
	current_scope->symbols = sym;
	current_scope->next_offset += sym->size;
	return sym->offset;
}

int insert_param(const char *name, Type type) {
	/* parâmetros serão alocados no escopo atual (deve ser o escopo da função) */
	if (!current_scope) return -1;
	if (find_in_scope(current_scope, name)) return -1;
	Symbol *sym = malloc(sizeof(Symbol));
	sym->name = strdup_local(name);
	sym->kind = KIND_VAR; /* parâmetro tratado como variável dentro do escopo */
	sym->type = type;
	sym->size = sizeof_type(type);
	sym->offset = current_scope->next_offset;
	sym->param_count = 0;
	sym->frame_size = 0;
	sym->next = current_scope->symbols;
	current_scope->symbols = sym;
	current_scope->next_offset += sym->size;
	return sym->offset;
}

int insert_func(const char *name, Type return_type) {
	if (!current_scope) symtab_init();
	/* funções somente podem ser definidas no escopo global (por enquanto) */
	Scope *target = current_scope;
	while (target->parent) target = target->parent; /* nível global */
	if (find_in_scope(target, name)) return -1;
	Symbol *sym = malloc(sizeof(Symbol));
	sym->name = strdup_local(name);
	sym->kind = KIND_FUNC;
	sym->type = return_type;
	sym->size = 0;
	sym->offset = 0;
	sym->param_count = 0;
	sym->frame_size = 0;
	sym->next = target->symbols;
	target->symbols = sym;
	return 0;
}

/* utilitários de debug */
void symtab_print_current(void) {
	if (!current_scope) {
		printf("<sem escopo>\n");
		return;
	}
	printf("Escopo '%s' (level=%d) - next_offset=%d\n", current_scope->name, current_scope->level, current_scope->next_offset);
	for (Symbol *s = current_scope->symbols; s; s = s->next) {
		printf("  %s: kind=%s type=%d size=%d offset=%d params=%d frame=%d\n",
			s->name,
			(s->kind==KIND_FUNC?"FUNC":"VAR"),
			(int)s->type,
			s->size,
			s->offset,
			s->param_count,
			s->frame_size);
	}
}

void symtab_print_all(void) {
	for (Scope *s = current_scope; s; s = s->parent) {
		printf("---\n");
		printf("Escopo '%s' (level=%d) - next_offset=%d\n", s->name, s->level, s->next_offset);
		for (Symbol *sym = s->symbols; sym; sym = sym->next) {
			printf("  %s: kind=%s type=%d size=%d offset=%d params=%d frame=%d\n",
				sym->name,
				(sym->kind==KIND_FUNC?"FUNC":"VAR"),
				(int)sym->type,
				sym->size,
				sym->offset,
				sym->param_count,
				sym->frame_size);
		}
	}
}
