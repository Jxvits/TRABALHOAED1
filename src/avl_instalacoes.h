#ifndef AVL_INSTALACOES_H
#define AVL_INSTALACOES_H

#include "modelo.h"

typedef struct NoAVL {
    Instalacao *dado;
    int altura;
    struct NoAVL *sae; // subárvore esquerda (UCs menores)
    struct NoAVL *sad; // subárvore direita (UCs maiores)
} NoAVL;

// Criação da entidade (alocação única)
Instalacao *criar_instalacao(int uc, const char *titular, int tipo);

// Operações principais da AVL
NoAVL *avl_inserir(NoAVL *raiz, Instalacao *inst, int *inseriu);
NoAVL *avl_buscar(NoAVL *raiz, int uc);
int    avl_atualizar(NoAVL *raiz, int uc, const char *novo_titular, int novo_tipo);
NoAVL *avl_remover(NoAVL *raiz, int uc, int *removeu);

// Consultas sugeridas no Módulo 1
void avl_listar_todas(NoAVL *raiz);
void avl_listar_sem_energia(NoAVL *raiz);
int  avl_contar_sem_energia(NoAVL *raiz);
void avl_listar_por_tipo(NoAVL *raiz, int tipo);

// Liberação total da memória (para o Valgrind zerar!)
void avl_liberar(NoAVL *raiz);

#endif