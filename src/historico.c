#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "historico.h"

// ---------------------------------------------------------------
// BASE: iniciar e inserir
// ---------------------------------------------------------------

// 1) Historico vazio
void hist_iniciar(Historico *h) {
    h->inicio = NULL;
    h->fim = NULL;
    h->qtd = 0;
    h->pagina_atual = NULL;
    h->numero_pagina = 1;
}

// 2) Insere no INICIO (o mais recente aparece primeiro). Reaproveita o no: so mexe em ponteiros. O(1)
void hist_inserir(Historico *h, NoChamado *no) {
    if (no == NULL) {
        return;
    }

    no->ant = NULL;
    no->prox = h->inicio;
    if (h->inicio != NULL) {
        h->inicio->ant = no;
    } else {
        h->fim = no;            // lista estava vazia: o novo tambem e o ultimo
    }
    h->inicio = no;
    h->qtd++;

    h->pagina_atual = h->inicio;    // novo registro: a exibicao volta para a pagina 1
    h->numero_pagina = 1;
}

// ---------------------------------------------------------------
// APRESENTACAO DE UM CHAMADO
// ---------------------------------------------------------------

static const char *nome_tipo_chamado(int tipo) {
    switch (tipo) {
        case CHAMADO_FIO_CAIDO:        return "Fio caido";
        case CHAMADO_POSTE_DANIFICADO: return "Poste danificado";
        case CHAMADO_TRANSFORMADOR:    return "Transformador com defeito";
        case CHAMADO_FALTA_ENERGIA:    return "Falta de energia";
        default:                       return "Desconhecido";
    }
}

static const char *nome_status_chamado(int status) {
    switch (status) {
        case CHAMADO_ABERTO:         return "Aberto";
        case CHAMADO_EM_ATENDIMENTO: return "Em atendimento";
        case CHAMADO_CONCLUIDO:      return "Concluido";
        case CHAMADO_CANCELADO:      return "Cancelado";
        default:                     return "Desconhecido";
    }
}

static void imprimir_chamado(const Chamado *c) {
    printf("#%d | UC %d | %s | Urgencia %d | %s | Equipe: %s\n",
           c->ordem_chegada, c->uc_instalacao, nome_tipo_chamado(c->tipo), c->urgencia,
           nome_status_chamado(c->status),
           c->nome_equipe[0] != '\0' ? c->nome_equipe : "-");
}

// ---------------------------------------------------------------
// NAVEGACAO EM PAGINAS DE 5
// ---------------------------------------------------------------

static int total_paginas(const Historico *h) {
    return (h->qtd + TAM_PAGINA - 1) / TAM_PAGINA;
}

// 3) Mostra a pagina atual (so o que houver, ate 5 chamados)
void hist_mostrar_pagina(Historico *h) {
    if (h->qtd == 0) {
        printf("Historico vazio.\n");
        return;
    }

    printf("--- Historico: pagina %d de %d (%d chamados) ---\n",
           h->numero_pagina, total_paginas(h), h->qtd);

    NoChamado *no = h->pagina_atual;
    for (int i = 0; i < TAM_PAGINA && no != NULL; i++) {
        imprimir_chamado(no->dado);
        no = no->prox;
    }
}

// 4) Avanca 5 nos a partir do inicio da pagina atual. So muda se existir pagina seguinte.
int hist_proxima_pagina(Historico *h) {
    NoChamado *no = h->pagina_atual;
    for (int i = 0; i < TAM_PAGINA && no != NULL; i++) {
        no = no->prox;
    }
    if (no == NULL) {
        return 0;                       // a pagina atual ja e a ultima
    }
    h->pagina_atual = no;
    h->numero_pagina++;
    return 1;
}

// 5) Volta 5 nos usando o ponteiro ant: nao percorre a lista desde o comeco
int hist_pagina_anterior(Historico *h) {
    NoChamado *no = h->pagina_atual;
    if (no == NULL || no->ant == NULL) {
        return 0;                       // ja esta na primeira pagina
    }
    for (int i = 0; i < TAM_PAGINA && no->ant != NULL; i++) {
        no = no->ant;
    }
    h->pagina_atual = no;
    h->numero_pagina--;
    return 1;
}

// 6) Volta a exibicao para a pagina 1
void hist_primeira_pagina(Historico *h) {
    h->pagina_atual = h->inicio;
    h->numero_pagina = 1;
}

// ---------------------------------------------------------------
// CONSULTAS ESTRATEGICAS
// Um unico percurso generico; cada consulta so fornece o seu "filtro".
// ---------------------------------------------------------------

typedef int (*Filtro)(const Chamado *c, const char *texto, int numero);

static int filtro_equipe(const Chamado *c, const char *texto, int numero) {
    (void)numero;
    return strcmp(c->nome_equipe, texto) == 0;
}

static int filtro_uc(const Chamado *c, const char *texto, int numero) {
    (void)texto;
    return c->uc_instalacao == numero;
}

static int filtro_cancelados(const Chamado *c, const char *texto, int numero) {
    (void)texto;
    (void)numero;
    return c->status == CHAMADO_CANCELADO;
}

static int filtro_tipo(const Chamado *c, const char *texto, int numero) {
    (void)texto;
    return c->tipo == numero;
}

// Percorre do mais recente ao mais antigo e imprime os que passam no filtro
static void listar_filtrado(Historico *h, Filtro filtro, const char *texto, int numero) {
    int achados = 0;
    for (NoChamado *no = h->inicio; no != NULL; no = no->prox) {
        if (filtro(no->dado, texto, numero)) {
            imprimir_chamado(no->dado);
            achados++;
        }
    }
    if (achados == 0) {
        printf("Nenhum chamado encontrado.\n");
    } else {
        printf("Total: %d\n", achados);
    }
}

void hist_consulta_por_equipe(Historico *h, const char *nome) {
    printf("--- Chamados atendidos pela equipe \"%s\" ---\n", nome);
    listar_filtrado(h, filtro_equipe, nome, 0);
}

void hist_consulta_por_uc(Historico *h, int uc) {
    printf("--- Chamados da instalacao UC %d ---\n", uc);
    listar_filtrado(h, filtro_uc, NULL, uc);
}

void hist_consulta_cancelados(Historico *h) {
    printf("--- Chamados cancelados ---\n");
    listar_filtrado(h, filtro_cancelados, NULL, 0);
}

void hist_consulta_por_tipo(Historico *h, int tipo) {
    printf("--- Chamados do tipo \"%s\" ---\n", nome_tipo_chamado(tipo));
    listar_filtrado(h, filtro_tipo, NULL, tipo);
}

// ---------------------------------------------------------------
// LIBERAR
// ---------------------------------------------------------------

// 7) Libera todos os nos e os chamados guardados no historico
void hist_liberar(Historico *h) {
    NoChamado *no = h->inicio;
    while (no != NULL) {
        NoChamado *prox = no->prox;
        free(no->dado);
        free(no);
        no = prox;
    }
    hist_iniciar(h);
}