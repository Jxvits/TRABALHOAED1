#ifndef HEAP_H
#define HEAP_H

#include "modelo.h"

// Modulo 2: Min-Heap de NoChamado* (vetor dinamico: 4 -> 8 -> 16 ...)
// Criterio: menor urgencia primeiro; empate -> menor ordem_chegada
typedef struct {
    NoChamado **v;
    int tam;
    int cap;
} Heap;

void heap_iniciar(Heap *h);
int  heap_inserir(Heap *h, NoChamado *no);          // O(log n)
NoChamado *heap_topo(Heap *h);                      // O(1)
NoChamado *heap_remover_topo(Heap *h);              // O(log n)
NoChamado *heap_remover_por_uc(Heap *h, int uc);    // cancelamento
NoChamado *heap_buscar_por_uc(Heap *h, int uc);
void heap_listar(Heap *h);
void heap_liberar(Heap *h);                         // libera o vetor, nos e chamados restantes

#endif
