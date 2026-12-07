#ifndef ARVORE_B_MAIS_H
#define ARVORE_B_MAIS_H

#include <stdio.h>
#include "funcionarios.h"

#define ORDEM_D 2
#define MAX_CHAVES (2 * ORDEM_D)
#define SEM_PAGINA -1L

typedef struct MetadadosBMais {
    long raiz;
    int raiz_eh_folha;
    long n_paginas_indice;
    long n_paginas_dados;
    long livre_indice;
    long livre_dados;
} TMetadadosBMais;

typedef struct NoIndice {
    int m;
    int aponta_folhas;
    long pai;
    char s[MAX_CHAVES][TAM_NOME];
    long p[MAX_CHAVES + 1];
} TNoIndice;

typedef struct NoDados {
    int m;
    long pai;
    long prox;
    TFunc reg[MAX_CHAVES];
} TNoDados;

typedef struct ArvoreBMais {
    FILE *meta;
    FILE *indice;
    FILE *dados;
    TMetadadosBMais info;
} TArvoreBMais;

TArvoreBMais *bmais_criar(const char *nome_meta, const char *nome_indice, const char *nome_dados);
TArvoreBMais *bmais_abrir(const char *nome_meta, const char *nome_indice, const char *nome_dados);
void bmais_fechar(TArvoreBMais *t);

void FindSeparator(char *key1, char *key2, char *sep);

TFunc *bmais_buscar(TArvoreBMais *t, const char *nome_digitado);
int bmais_inserir(TArvoreBMais *t, const TFunc *original);
int bmais_remover(TArvoreBMais *t, const char *nome_digitado);

void bmais_imprimir(TArvoreBMais *t);
void bmais_criar_da_base(TArvoreBMais *t, FILE *arq, int nFunc);

#endif
