#include <stdlib.h>
#include <string.h>
#include "arvore_b_mais.h"

static void le_indice(TArvoreBMais *t, long pag, TNoIndice *no) {
    fseek(t->indice, pag * (long) sizeof(TNoIndice), SEEK_SET);
    if (fread(no, sizeof(TNoIndice), 1, t->indice) != 1) {
        printf("Erro ao ler a pagina %ld do arquivo de indice\n", pag);
        memset(no, 0, sizeof(TNoIndice));
    }
}

static void grava_indice(TArvoreBMais *t, long pag, const TNoIndice *no) {
    fseek(t->indice, pag * (long) sizeof(TNoIndice), SEEK_SET);
    fwrite(no, sizeof(TNoIndice), 1, t->indice);
}

static void le_dados(TArvoreBMais *t, long pag, TNoDados *no) {
    fseek(t->dados, pag * (long) sizeof(TNoDados), SEEK_SET);
    if (fread(no, sizeof(TNoDados), 1, t->dados) != 1) {
        printf("Erro ao ler a pagina %ld do arquivo de dados\n", pag);
        memset(no, 0, sizeof(TNoDados));
    }
}

static void grava_dados(TArvoreBMais *t, long pag, const TNoDados *no) {
    fseek(t->dados, pag * (long) sizeof(TNoDados), SEEK_SET);
    fwrite(no, sizeof(TNoDados), 1, t->dados);
}

static void grava_meta(TArvoreBMais *t) {
    fseek(t->meta, 0, SEEK_SET);
    fwrite(&t->info, sizeof(TMetadadosBMais), 1, t->meta);
}

static void descarrega(TArvoreBMais *t) {
    grava_meta(t);
    fflush(t->meta);
    fflush(t->indice);
    fflush(t->dados);
}

static long nova_pagina_indice(TArvoreBMais *t) {
    if (t->info.livre_indice != SEM_PAGINA) {
        long pag = t->info.livre_indice;
        TNoIndice livre;
        le_indice(t, pag, &livre);
        t->info.livre_indice = livre.pai;
        return pag;
    }
    return t->info.n_paginas_indice++;
}

static long nova_pagina_dados(TArvoreBMais *t) {
    if (t->info.livre_dados != SEM_PAGINA) {
        long pag = t->info.livre_dados;
        TNoDados livre;
        le_dados(t, pag, &livre);
        t->info.livre_dados = livre.pai;
        return pag;
    }
    return t->info.n_paginas_dados++;
}

static void libera_pagina_indice(TArvoreBMais *t, long pag) {
    TNoIndice no;
    memset(&no, 0, sizeof(no));
    no.m = -1;
    no.pai = t->info.livre_indice;
    grava_indice(t, pag, &no);
    t->info.livre_indice = pag;
}

static void libera_pagina_dados(TArvoreBMais *t, long pag) {
    TNoDados no;
    memset(&no, 0, sizeof(no));
    no.m = -1;
    no.pai = t->info.livre_dados;
    grava_dados(t, pag, &no);
    t->info.livre_dados = pag;
}
TArvoreBMais *bmais_criar(const char *nome_meta, const char *nome_indice, const char *nome_dados) {
    TArvoreBMais *t = (TArvoreBMais *) malloc(sizeof(TArvoreBMais));
    if (t == NULL) return NULL;
    t->meta = fopen(nome_meta, "wb+");
    t->indice = fopen(nome_indice, "wb+");
    t->dados = fopen(nome_dados, "wb+");
    if (t->meta == NULL || t->indice == NULL || t->dados == NULL) {
        printf("Erro ao criar os arquivos da arvore B+\n");
        if (t->meta) fclose(t->meta);
        if (t->indice) fclose(t->indice);
        if (t->dados) fclose(t->dados);
        free(t);
        return NULL;
    }
    t->info.raiz = 0;
    t->info.raiz_eh_folha = 1;
    t->info.n_paginas_indice = 0;
    t->info.n_paginas_dados = 1;
    t->info.livre_indice = SEM_PAGINA;
    t->info.livre_dados = SEM_PAGINA;

    TNoDados folha;
    memset(&folha, 0, sizeof(folha));
    folha.m = 0;
    folha.pai = SEM_PAGINA;
    folha.prox = SEM_PAGINA;
    grava_dados(t, 0, &folha);
    descarrega(t);
    return t;
}

TArvoreBMais *bmais_abrir(const char *nome_meta, const char *nome_indice, const char *nome_dados) {
    TArvoreBMais *t = (TArvoreBMais *) malloc(sizeof(TArvoreBMais));
    if (t == NULL) return NULL;
    t->meta = fopen(nome_meta, "rb+");
    t->indice = fopen(nome_indice, "rb+");
    t->dados = fopen(nome_dados, "rb+");
    if (t->meta == NULL || t->indice == NULL || t->dados == NULL ||
        fread(&t->info, sizeof(TMetadadosBMais), 1, t->meta) != 1) {
        printf("Erro ao abrir os arquivos da arvore B+\n");
        if (t->meta) fclose(t->meta);
        if (t->indice) fclose(t->indice);
        if (t->dados) fclose(t->dados);
        free(t);
        return NULL;
    }
    return t;
}

void bmais_fechar(TArvoreBMais *t) {
    if (t == NULL) return;
    descarrega(t);
    fclose(t->meta);
    fclose(t->indice);
    fclose(t->dados);
    free(t);
}

void FindSeparator(char *key1, char *key2, char *sep) {
    while (1) {                         
        *sep = *key2; sep++;            
        if (*key2 != *key1) break;
        if (*key2 == 0) break;          
        key1++;
        key2++;                        
    }
    *sep = 0;                          
}


static void normaliza_nome(char *dst, const char *src) {
    while (*src == ' ') src++;
    strncpy(dst, src, TAM_NOME - 1);
    dst[TAM_NOME - 1] = 0;
    int n = (int) strlen(dst);
    while (n > 0 && dst[n - 1] == ' ') dst[--n] = 0;
}

static int posicao_filho(const TNoIndice *no, long pag) {
    for (int i = 0; i <= no->m; i++)
        if (no->p[i] == pag) return i;
    return -1;
}

static void atualiza_pai(TArvoreBMais *t, long pag_filho, int filho_eh_folha, long novo_pai) {
    if (filho_eh_folha) {
        TNoDados folha;
        le_dados(t, pag_filho, &folha);
        folha.pai = novo_pai;
        grava_dados(t, pag_filho, &folha);
    } else {
        TNoIndice no;
        le_indice(t, pag_filho, &no);
        no.pai = novo_pai;
        grava_indice(t, pag_filho, &no);
    }
}


static long achar_folha(TArvoreBMais *t, const char *chave) {
    if (t->info.raiz_eh_folha) return t->info.raiz;
    long pag = t->info.raiz;
    TNoIndice no;
    while (1) {
        le_indice(t, pag, &no);
        int i = 0;
        while (i < no.m && strcmp(no.s[i], chave) <= 0) i++;
        if (no.aponta_folhas) return no.p[i];
        pag = no.p[i];
    }
}

static long primeira_folha(TArvoreBMais *t) {
    if (t->info.raiz_eh_folha) return t->info.raiz;
    long pag = t->info.raiz;
    TNoIndice no;
    while (1) {
        le_indice(t, pag, &no);
        if (no.aponta_folhas) return no.p[0];
        pag = no.p[0];
    }
}


TFunc *bmais_buscar(TArvoreBMais *t, const char *nome_digitado) {
    char nome[TAM_NOME];
    normaliza_nome(nome, nome_digitado);
    long pf = achar_folha(t, nome);      
    TNoDados folha;
    le_dados(t, pf, &folha);
    for (int i = 0; i < folha.m; i++) {
        int c = strcmp(folha.reg[i].nome, nome);
        if (c == 0) {
            TFunc *r = (TFunc *) malloc(sizeof(TFunc));
            *r = folha.reg[i];
            return r;
        }
        if (c > 0) break;
    }
    return NULL;
}


static void inserir_no_pai(TArvoreBMais *t, long pag_pai, long pag_esq, const char *sep,
                           long pag_dir, int filhos_sao_folhas) {
    if (pag_pai == SEM_PAGINA) {
       
        long pr = nova_pagina_indice(t);
        TNoIndice raiz;
        memset(&raiz, 0, sizeof(raiz));
        raiz.m = 1;
        raiz.aponta_folhas = filhos_sao_folhas;
        raiz.pai = SEM_PAGINA;
        raiz.p[0] = pag_esq;
        raiz.p[1] = pag_dir;
        strcpy(raiz.s[0], sep);
        grava_indice(t, pr, &raiz);
        atualiza_pai(t, pag_esq, filhos_sao_folhas, pr);
        atualiza_pai(t, pag_dir, filhos_sao_folhas, pr);
        t->info.raiz = pr;
        t->info.raiz_eh_folha = 0;
        return;
    }

    TNoIndice pai;
    le_indice(t, pag_pai, &pai);
    int pos = posicao_filho(&pai, pag_esq);

    if (pai.m < MAX_CHAVES) {
        
        for (int i = pai.m; i > pos; i--) strcpy(pai.s[i], pai.s[i - 1]);
        for (int i = pai.m + 1; i > pos + 1; i--) pai.p[i] = pai.p[i - 1];
        strcpy(pai.s[pos], sep);
        pai.p[pos + 1] = pag_dir;
        pai.m++;
        grava_indice(t, pag_pai, &pai);
        return;
    }

   
    char tmp_s[MAX_CHAVES + 1][TAM_NOME];
    long tmp_p[MAX_CHAVES + 2];
    for (int i = 0, j = 0; i <= MAX_CHAVES; i++) {
        if (i == pos) strcpy(tmp_s[i], sep);
        else strcpy(tmp_s[i], pai.s[j++]);
    }
    for (int i = 0, j = 0; i <= MAX_CHAVES + 1; i++) {
        if (i == pos + 1) tmp_p[i] = pag_dir;
        else tmp_p[i] = pai.p[j++];
    }

    int n_esq = ORDEM_D;                    
    int n_dir = MAX_CHAVES - ORDEM_D;      
    char sobe[TAM_NOME];
    strcpy(sobe, tmp_s[n_esq]);             

    long pn = nova_pagina_indice(t);
    TNoIndice nova;
    memset(&nova, 0, sizeof(nova));
    nova.aponta_folhas = pai.aponta_folhas;
    nova.pai = pai.pai;

    pai.m = n_esq;
    for (int i = 0; i < n_esq; i++) strcpy(pai.s[i], tmp_s[i]);
    for (int i = 0; i <= n_esq; i++) pai.p[i] = tmp_p[i];

    nova.m = n_dir;
    for (int i = 0; i < n_dir; i++) strcpy(nova.s[i], tmp_s[n_esq + 1 + i]);
    for (int i = 0; i <= n_dir; i++) nova.p[i] = tmp_p[n_esq + 1 + i];

    grava_indice(t, pag_pai, &pai);
    grava_indice(t, pn, &nova);

    
    for (int i = 0; i <= n_dir; i++)
        atualiza_pai(t, nova.p[i], nova.aponta_folhas, pn);

    inserir_no_pai(t, pai.pai, pag_pai, sobe, pn, 0);
}

int bmais_inserir(TArvoreBMais *t, const TFunc *original) {
    TFunc copia = *original;
    normaliza_nome(copia.nome, original->nome);
    const TFunc *f = &copia;
    long pf = achar_folha(t, f->nome);
    TNoDados folha;
    le_dados(t, pf, &folha);

    int pos = 0;
    while (pos < folha.m && strcmp(folha.reg[pos].nome, f->nome) < 0) pos++;
    if (pos < folha.m && strcmp(folha.reg[pos].nome, f->nome) == 0) return 0;   
    if (folha.m < MAX_CHAVES) {
        
        for (int i = folha.m; i > pos; i--) folha.reg[i] = folha.reg[i - 1];
        folha.reg[pos] = *f;
        folha.m++;
        grava_dados(t, pf, &folha);
        descarrega(t);
        return 1;
    }

    
    TFunc tmp[MAX_CHAVES + 1];
    for (int i = 0, j = 0; i <= MAX_CHAVES; i++) {
        if (i == pos) tmp[i] = *f;
        else tmp[i] = folha.reg[j++];
    }
    int n_esq = ORDEM_D;                      
    int n_dir = MAX_CHAVES + 1 - n_esq;
    long pn = nova_pagina_dados(t);
    TNoDados nova;
    memset(&nova, 0, sizeof(nova));
    for (int i = 0; i < n_esq; i++) folha.reg[i] = tmp[i];
    folha.m = n_esq;
    for (int i = 0; i < n_dir; i++) nova.reg[i] = tmp[n_esq + i];
    nova.m = n_dir;
    nova.pai = folha.pai;
    nova.prox = folha.prox;                   
    folha.prox = pn;
    grava_dados(t, pf, &folha);
    grava_dados(t, pn, &nova);

    
    char sep[TAM_NOME];
    FindSeparator(tmp[n_esq - 1].nome, tmp[n_esq].nome, sep);
    inserir_no_pai(t, folha.pai, pf, sep, pn, 1);

    descarrega(t);
    return 1;
}


static void corrige_indice(TArvoreBMais *t, long pag);


static void corrige_folha(TArvoreBMais *t, long pf, long pag_pai) {
    TNoIndice pai;
    le_indice(t, pag_pai, &pai);
    int idx = posicao_filho(&pai, pf);
    int e = (idx > 0) ? idx - 1 : idx;
    long pag_e = pai.p[e], pag_d = pai.p[e + 1];

    TNoDados E, D;
    le_dados(t, pag_e, &E);
    le_dados(t, pag_d, &D);
    TNoDados *irmao = (idx > 0) ? &E : &D;

    if (irmao->m > ORDEM_D) {
        
        TFunc tmp[2 * MAX_CHAVES];
        int total = 0;
        for (int i = 0; i < E.m; i++) tmp[total++] = E.reg[i];
        for (int i = 0; i < D.m; i++) tmp[total++] = D.reg[i];
        int n_esq = total / 2;
        E.m = n_esq;
        for (int i = 0; i < E.m; i++) E.reg[i] = tmp[i];
        D.m = total - n_esq;
        for (int i = 0; i < D.m; i++) D.reg[i] = tmp[n_esq + i];
        grava_dados(t, pag_e, &E);
        grava_dados(t, pag_d, &D);
        FindSeparator(E.reg[E.m - 1].nome, D.reg[0].nome, pai.s[e]);
        grava_indice(t, pag_pai, &pai);
    } else {
        
        for (int i = 0; i < D.m; i++) E.reg[E.m + i] = D.reg[i];
        E.m += D.m;
        E.prox = D.prox;
        grava_dados(t, pag_e, &E);
        libera_pagina_dados(t, pag_d);
        for (int i = e; i < pai.m - 1; i++) strcpy(pai.s[i], pai.s[i + 1]);
        for (int i = e + 1; i < pai.m; i++) pai.p[i] = pai.p[i + 1];
        pai.m--;
        grava_indice(t, pag_pai, &pai);
        corrige_indice(t, pag_pai);             
    }
}


static void corrige_indice(TArvoreBMais *t, long pag) {
    TNoIndice no;
    le_indice(t, pag, &no);

    if (pag == t->info.raiz) {
        if (no.m == 0) {
           
            long filho = no.p[0];
            atualiza_pai(t, filho, no.aponta_folhas, SEM_PAGINA);
            t->info.raiz = filho;
            t->info.raiz_eh_folha = no.aponta_folhas;
            libera_pagina_indice(t, pag);
        }
        return;
    }
    if (no.m >= ORDEM_D) return;

    TNoIndice pai;
    le_indice(t, no.pai, &pai);
    long pag_pai = no.pai;
    int idx = posicao_filho(&pai, pag);
    int e = (idx > 0) ? idx - 1 : idx;
    long pag_e = pai.p[e], pag_d = pai.p[e + 1];

    TNoIndice E, D;
    le_indice(t, pag_e, &E);
    le_indice(t, pag_d, &D);
    TNoIndice *irmao = (idx > 0) ? &E : &D;

    if (irmao->m > ORDEM_D) {
        
        char tmp_s[2 * MAX_CHAVES + 1][TAM_NOME];
        long tmp_p[2 * MAX_CHAVES + 2];
        int k = 0, q = 0;
        for (int i = 0; i < E.m; i++) strcpy(tmp_s[k++], E.s[i]);
        strcpy(tmp_s[k++], pai.s[e]);
        for (int i = 0; i < D.m; i++) strcpy(tmp_s[k++], D.s[i]);
        for (int i = 0; i <= E.m; i++) tmp_p[q++] = E.p[i];
        for (int i = 0; i <= D.m; i++) tmp_p[q++] = D.p[i];
        int total = k;
        int n_esq = total / 2;

        E.m = n_esq;
        for (int i = 0; i < n_esq; i++) strcpy(E.s[i], tmp_s[i]);
        for (int i = 0; i <= n_esq; i++) E.p[i] = tmp_p[i];
        strcpy(pai.s[e], tmp_s[n_esq]);          
        D.m = total - n_esq - 1;
        for (int i = 0; i < D.m; i++) strcpy(D.s[i], tmp_s[n_esq + 1 + i]);
        for (int i = 0; i <= D.m; i++) D.p[i] = tmp_p[n_esq + 1 + i];

        grava_indice(t, pag_e, &E);
        grava_indice(t, pag_d, &D);
        grava_indice(t, pag_pai, &pai);
        for (int i = 0; i <= E.m; i++) atualiza_pai(t, E.p[i], E.aponta_folhas, pag_e);
        for (int i = 0; i <= D.m; i++) atualiza_pai(t, D.p[i], D.aponta_folhas, pag_d);
    } else {
        strcpy(E.s[E.m], pai.s[e]);
        for (int i = 0; i < D.m; i++) strcpy(E.s[E.m + 1 + i], D.s[i]);
        for (int i = 0; i <= D.m; i++) E.p[E.m + 1 + i] = D.p[i];
        int antigo_m_e = E.m;
        E.m = E.m + 1 + D.m;
        grava_indice(t, pag_e, &E);
        for (int i = antigo_m_e + 1; i <= E.m; i++)
            atualiza_pai(t, E.p[i], E.aponta_folhas, pag_e);   
        libera_pagina_indice(t, pag_d);

        for (int i = e; i < pai.m - 1; i++) strcpy(pai.s[i], pai.s[i + 1]);
        for (int i = e + 1; i < pai.m; i++) pai.p[i] = pai.p[i + 1];
        pai.m--;
        grava_indice(t, pag_pai, &pai);
        corrige_indice(t, pag_pai);
    }
}

int bmais_remover(TArvoreBMais *t, const char *nome_digitado) {
    char nome[TAM_NOME];
    normaliza_nome(nome, nome_digitado);
    long pf = achar_folha(t, nome);
    TNoDados folha;
    le_dados(t, pf, &folha);

    int pos = -1;
    for (int i = 0; i < folha.m; i++)
        if (strcmp(folha.reg[i].nome, nome) == 0) { pos = i; break; }
    if (pos < 0) return 0;

    
    for (int i = pos; i < folha.m - 1; i++) folha.reg[i] = folha.reg[i + 1];
    folha.m--;
    grava_dados(t, pf, &folha);

    if (!t->info.raiz_eh_folha && folha.m < ORDEM_D)
        corrige_folha(t, pf, folha.pai);

    descarrega(t);
    return 1;
}


void bmais_imprimir(TArvoreBMais *t) {
    printf("\n=== Arvore B+ de prefixo simples (ordem d = %d: ate %d chaves por no) ===\n",
           ORDEM_D, MAX_CHAVES);

    if (t->info.raiz_eh_folha) {
        printf("A raiz ainda e uma folha (pagina %ld do arquivo de dados); nao ha index set.\n", t->info.raiz);
    } else {
        printf("\nINDEX SET (separadores, nivel a nivel):\n");
        long cap = t->info.n_paginas_indice + 1;
        long *atual = (long *) malloc(sizeof(long) * cap);
        long *prox = (long *) malloc(sizeof(long) * cap);
        long n_atual = 1, n_prox;
        atual[0] = t->info.raiz;
        int nivel = 0, ultimo = 0;
        while (n_atual > 0 && !ultimo) {
            printf("  Nivel %d:", nivel);
            n_prox = 0;
            for (long k = 0; k < n_atual; k++) {
                TNoIndice no;
                le_indice(t, atual[k], &no);
                printf("  [");
                for (int i = 0; i < no.m; i++) printf("%s%s", i ? " | " : "", no.s[i]);
                printf("]");
                if (no.aponta_folhas) ultimo = 1;
                else for (int i = 0; i <= no.m; i++) prox[n_prox++] = no.p[i];
            }
            printf("\n");
            long *aux = atual; atual = prox; prox = aux;
            n_atual = n_prox;
            nivel++;
        }
        free(atual);
        free(prox);
    }

    printf("\nSEQUENCE SET (folhas encadeadas, pagina: registros):\n");
    long pag = primeira_folha(t);
    while (pag != SEM_PAGINA) {
        TNoDados folha;
        le_dados(t, pag, &folha);
        printf("  Folha %ld: ", pag);
        for (int i = 0; i < folha.m; i++)
            printf("%s(%d)%s", folha.reg[i].nome, folha.reg[i].cod, i < folha.m - 1 ? ", " : "");
        if (folha.m == 0) printf("(vazia)");
        printf("\n");
        pag = folha.prox;
    }
}

void bmais_criar_da_base(TArvoreBMais *t, FILE *arq, int nFunc) {
    for (int i = 0; i < nFunc; i++) {
        fseek(arq, i * tamanho_registro(), SEEK_SET);
        TFunc *f = le_funcionario(arq);
        if (f == NULL) break;
        bmais_inserir(t, f);
        free(f);
    }
}
