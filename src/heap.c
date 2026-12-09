#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "heap.h"

#define CAPACIDADE_INICIAL 4

// 1) Prepara um heap vazio (ainda sem vetor: ele nasce no 1o inserir)
void heap_iniciar(Heap *h) {
    h->v = NULL;
    h->tam = 0;
    h->cap = 0;
}

// 2) Criterio de prioridade: 1 se 'a' deve sair ANTES de 'b'
//    Menor urgencia primeiro; empate -> menor ordem_chegada (mais antigo)
static int tem_prioridade(NoChamado *a, NoChamado *b) {
    if (a->dado->urgencia != b->dado->urgencia) {
        return a->dado->urgencia < b->dado->urgencia;
    }
    return a->dado->ordem_chegada < b->dado->ordem_chegada;
}

// 3) Troca dois PONTEIROS do vetor (os nos nao sao copiados)
static void trocar(NoChamado **a, NoChamado **b) {
    NoChamado *tmp = *a;
    *a = *b;
    *b = tmp;
}

// 4) Garante espaco para mais um elemento: 0 -> 4 -> 8 -> 16 ...
//    Devolve 1 se ok, 0 se faltou memoria (o heap antigo continua valido)
static int garantir_capacidade(Heap *h) {
    if (h->tam < h->cap) {
        return 1;
    }
    int nova_cap = (h->cap == 0) ? CAPACIDADE_INICIAL : h->cap * 2;
    NoChamado **novo = realloc(h->v, nova_cap * sizeof(NoChamado *)); //#
    if (novo == NULL) {
        return 0;
    }
    h->v = novo;
    h->cap = nova_cap;
    return 1;
}

// 5) Sobe o elemento do indice i enquanto ele for mais urgente que o pai
static void subir(Heap *h, int i) {
    while (i > 0) {
        int pai = (i - 1) / 2;
        if (!tem_prioridade(h->v[i], h->v[pai])) {
            break;
        }
        trocar(&h->v[i], &h->v[pai]);
        i = pai;
    }
}

// 6) Desce o elemento do indice i enquanto algum filho for mais urgente
static void descer(Heap *h, int i) {
    while (1) {
        int esq = 2 * i + 1;
        int dir = 2 * i + 2;
        int melhor = i;

        if (esq < h->tam && tem_prioridade(h->v[esq], h->v[melhor])) {
            melhor = esq;
        }
        if (dir < h->tam && tem_prioridade(h->v[dir], h->v[melhor])) {
            melhor = dir;
        }
        if (melhor == i) {
            break;
        }
        trocar(&h->v[i], &h->v[melhor]);
        i = melhor;
    }
}

// ---------------------------------------------------------------
// PARTE 5.2 - INSERIR, CONSULTAR O TOPO, REMOVER O TOPO
// ---------------------------------------------------------------

// 7) Insere um no no heap. Devolve 1 se ok, 0 se faltou memoria. O(log n)
int heap_inserir(Heap *h, NoChamado *no) {
    if (!garantir_capacidade(h)) {
        return 0;
    }
    h->v[h->tam] = no;      // coloca no fim...
    subir(h, h->tam);       // ...e sobe ate o lugar certo
    h->tam++;
    return 1;
}

// 8) Consulta o proximo chamado SEM remover. O(1)
NoChamado *heap_topo(Heap *h) {
    if (h->tam == 0) {
        return NULL;
    }
    return h->v[0];
}

// 9) Remove e devolve o mais urgente (o NO e reaproveitado, nao liberado). O(log n)
NoChamado *heap_remover_topo(Heap *h) {
    if (h->tam == 0) {
        return NULL;
    }
    NoChamado *topo = h->v[0];
    h->tam--;
    if (h->tam > 0) {
        h->v[0] = h->v[h->tam];   // o ultimo vai para a raiz...
        descer(h, 0);             // ...e desce ate o lugar certo
    }
    topo->ant = NULL;             // o no sai limpo da Central
    topo->prox = NULL;
    return topo;
}

// ---------------------------------------------------------------
// PARTE 5.3 - BUSCAR, CANCELAR (REMOVER DO MEIO), LISTAR, LIBERAR
// ---------------------------------------------------------------

// 10) Procura o indice do chamado de uma UC no vetor. -1 se nao achar. O(n)
static int indice_da_uc(Heap *h, int uc) {
    for (int i = 0; i < h->tam; i++) {
        if (h->v[i]->dado->uc_instalacao == uc) {
            return i;
        }
    }
    return -1;
}

// 11) Devolve o chamado em espera daquela UC (ou NULL), sem remover
NoChamado *heap_buscar_por_uc(Heap *h, int uc) {
    int i = indice_da_uc(h, uc);
    return (i == -1) ? NULL : h->v[i];
}

// 12) Remove do MEIO do heap o chamado daquela UC (cancelamento).
//     Devolve o no (nao libera) ou NULL se nao existe. O(n) para achar + O(log n) para consertar
NoChamado *heap_remover_por_uc(Heap *h, int uc) { //#
    int i = indice_da_uc(h, uc);
    if (i == -1) {
        return NULL;
    }

    NoChamado *removido = h->v[i];
    h->tam--;
    if (i < h->tam) {
        h->v[i] = h->v[h->tam];   // o ultimo ocupa o buraco
        subir(h, i);              // ...pode precisar subir...
        descer(h, i);             // ...ou descer (so um dos dois faz algo)
    }
    removido->ant = NULL;
    removido->prox = NULL;
    return removido;
}

static const char *nome_tipo_chamado(int tipo) {
    const char *nome = "Desconhecido";

    switch (tipo) {
        case CHAMADO_FIO_CAIDO:
            nome = "Fio caido";
            break;
        case CHAMADO_POSTE_DANIFICADO:
            nome = "Poste danificado";
            break;
        case CHAMADO_TRANSFORMADOR:
            nome = "Transformador com defeito";
            break;
        case CHAMADO_FALTA_ENERGIA:
            nome = "Falta de energia";
            break;
    }

    return nome;
}

// 13) Lista os pendentes do mais urgente para o menos urgente, SEM alterar o heap.
//     Copia so o vetor de PONTEIROS para um heap temporario e desenfileira ele.
void heap_listar(Heap *h) {
    if (h->tam == 0) {
        printf("Nenhum chamado pendente.\n");
        return;
    }

    Heap tmp;
    tmp.v = malloc(h->tam * sizeof(NoChamado *));
    if (tmp.v == NULL) {
        printf("Sem memoria para listar os chamados.\n");
        return;
    }
    memcpy(tmp.v, h->v, h->tam * sizeof(NoChamado *));
    tmp.tam = h->tam;
    tmp.cap = h->tam;

    while (tmp.tam > 0) {
        NoChamado *no = heap_remover_topo(&tmp);
        printf("Chegada #%d | Urgencia %d | UC %d | %s\n",no->dado->ordem_chegada,no->dado->urgencia,no->dado->uc_instalacao, nome_tipo_chamado(no->dado->tipo));
    }
    free(tmp.v);
}

// 14) Libera o vetor e os chamados que ainda estao na Central
void heap_liberar(Heap *h) {
    for (int i = 0; i < h->tam; i++) {
        free(h->v[i]->dado);
        free(h->v[i]);
    }
    free(h->v);
    h->v = NULL;
    h->tam = 0;
    h->cap = 0;
}