#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "avl_instalacoes.h"

// 1) Aloca a entidade Instalacao UMA UNICA VEZ na memoria
Instalacao *criar_instalacao(int uc, const char *titular, int tipo) {
    Instalacao *inst = malloc(sizeof(Instalacao));
    if (inst == NULL) {
        return NULL;
    }

    inst->uc = uc;
    strncpy(inst->titular, titular, 99);
    inst->titular[99] = '\0'; // garante que a string termina corretamente
    inst->tipo = tipo;
    inst->status = STATUS_COM_ENERGIA; // toda instalacao nasce com energia

    return inst;
}

// 2) Aloca o no da arvore que guarda apenas o PONTEIRO para a Instalacao
static NoAVL *criar_no_avl(Instalacao *inst) {  //#
    NoAVL *novo = malloc(sizeof(NoAVL));
    if (novo == NULL) {
        return NULL;
    }

    novo->dado = inst;
    novo->altura = 1; // um no recem-criado (folha) tem altura 1
    novo->sae = NULL;
    novo->sad = NULL;

    return novo;
}

// 3) Retorna a altura do no em O(1). Se o no for NULL, altura e 0.
static int altura_no(NoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    return no->altura;
}

// 4) Retorna o maior entre dois numeros (ajuda a atualizar a altura)
static int maior(int a, int b) {
    if (a > b) {
        return a;
    } else {
        return b;
    }
}
// 5) Recalcula a altura do no olhando apenas os dois filhos diretos: 1 + maior(esq, dir)
static void atualizar_altura(NoAVL *no) {
    if (no != NULL) {
        no->altura = 1 + maior(altura_no(no->sae), altura_no(no->sad));
    }
}

// 6) Calcula o Fator de Balanceamento (FB = altura esquerda - altura direita)
static int fator_balanceamento(NoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    return altura_no(no->sae) - altura_no(no->sad);
}

// ---------------------------------------------------------------
// PARTE 4.2 - ROTACOES (cada uma devolve a nova raiz da subarvore)
// ---------------------------------------------------------------

// 7) Rotacao simples a direita: o filho esquerdo vira a nova raiz
static NoAVL *rotacao_direita(NoAVL *y) {
    NoAVL *x  = y->sae;
    NoAVL *t2 = x->sad;   // subarvore que "muda de pai"

    x->sad = y;
    y->sae = t2;

    atualizar_altura(y);  // y primeiro: agora ele e filho de x
    atualizar_altura(x);
    return x;             // nova raiz desta subarvore
}

// 8) Rotacao simples a esquerda: o filho direito vira a nova raiz
static NoAVL *rotacao_esquerda(NoAVL *x) {
    NoAVL *y  = x->sad;
    NoAVL *t2 = y->sae;

    y->sae = x;
    x->sad = t2;

    atualizar_altura(x);  // x primeiro: agora ele e filho de y
    atualizar_altura(y);
    return y;
}

// 9) Atualiza a altura e corrige o desbalanceamento, se houver
static NoAVL *balancear(NoAVL *no) {
    if (no == NULL) {
        return NULL;
    }
    atualizar_altura(no);
    int fb = fator_balanceamento(no);

    if (fb > 1) {                                    // pesou para a esquerda
        if (fator_balanceamento(no->sae) < 0) {      // caso esquerda-direita
            no->sae = rotacao_esquerda(no->sae);
        }
        return rotacao_direita(no);
    }
    if (fb < -1) {                                   // pesou para a direita
        if (fator_balanceamento(no->sad) > 0) {      // caso direita-esquerda
            no->sad = rotacao_direita(no->sad);
        }
        return rotacao_esquerda(no);
    }
    return no;                                       // ja estava balanceado
}
// ---------------------------------------------------------------
// PARTE 4.3 - INSERIR, BUSCAR, ATUALIZAR
// ---------------------------------------------------------------

// 10) Insere pela UC e devolve a nova raiz.

//  *inseriu = 1 se inseriu; 0 se a UC ja existe (ou faltou memoria).
//  Se NAO inseriu, a Instalacao continua pertencendo a QUEM chamou.
NoAVL *avl_inserir(NoAVL *raiz, Instalacao *inst, int *inseriu) {
    if (raiz == NULL) {                       // achou o lugar: cria o no
        NoAVL *novo = criar_no_avl(inst);
        *inseriu = (novo != NULL);
        return novo;
    }

    if (inst->uc < raiz->dado->uc) {
        raiz->sae = avl_inserir(raiz->sae, inst, inseriu);
    } else if (inst->uc > raiz->dado->uc) {
        raiz->sad = avl_inserir(raiz->sad, inst, inseriu);
    } else {                                  // UC igual: duplicada
        *inseriu = 0;
        return raiz;
    }

    return balancear(raiz);                   // volta corrigindo a arvore
}

// 11) Busca pela UC. Devolve o no (ou NULL). Iterativa: sem recursao, O(log n).
NoAVL *avl_buscar(NoAVL *raiz, int uc) {
    while (raiz != NULL) {
        if (uc == raiz->dado->uc) {
            return raiz;
        }
        if (uc < raiz->dado->uc) {
            raiz = raiz->sae;
        } else {
            raiz = raiz->sad;
        }
    }
    return NULL;
}
// 12) Atualiza titular e tipo. A UC (chave) e o status NAO mudam aqui.
//     Devolve 1 se atualizou, 0 se a UC nao existe.
int avl_atualizar(NoAVL *raiz, int uc, const char *novo_titular, int novo_tipo) {
    NoAVL *no = avl_buscar(raiz, uc);
    if (no == NULL) {
        return 0;
    }
    strncpy(no->dado->titular, novo_titular, 99);
    no->dado->titular[99] = '\0';
    no->dado->tipo = novo_tipo;
    return 1;
}

// ---------------------------------------------------------------
// PARTE 4.4 - REMOVER, CONSULTAS E LIBERAR MEMORIA
// ---------------------------------------------------------------

// 13) Desliga da arvore o no de MENOR UC da subarvore e o devolve em *minimo.
//     Retorna a nova raiz da subarvore (ja rebalanceada).
static NoAVL *destacar_minimo(NoAVL *no, NoAVL **minimo) {
    if (no->sae == NULL) {          // chegou no menor: seu filho direito sobe
        *minimo = no;
        return no->sad;
    }
    no->sae = destacar_minimo(no->sae, minimo); //#
    return balancear(no);
}

// 14) Remove a instalacao da UC informada. Devolve a nova raiz.
//     *removeu = 1 se removeu; 0 se a UC nao existe.
//     LIBERA o no E a Instalacao (a entidade deixa de existir no sistema).
//     Quem chama deve checar antes se a instalacao nao tem chamado ativo.
NoAVL *avl_remover(NoAVL *raiz, int uc, int *removeu) {
    if (raiz == NULL) {
        *removeu = 0;
        return NULL;
    }

    if (uc < raiz->dado->uc) {
        raiz->sae = avl_remover(raiz->sae, uc, removeu);
    } else if (uc > raiz->dado->uc) {
        raiz->sad = avl_remover(raiz->sad, uc, removeu);
    } else {
        *removeu = 1;

        // Caso 1 e 2: zero ou um filho -> o filho (ou NULL) ocupa o lugar
        if (raiz->sae == NULL || raiz->sad == NULL) {
            NoAVL *filho = (raiz->sae != NULL) ? raiz->sae : raiz->sad;
            free(raiz->dado);
            free(raiz);
            return filho;
        }

        // Caso 3: dois filhos -> o sucessor (menor da direita) ocupa o lugar.
        // O PROPRIO no do sucessor e reaproveitado: so mudam ponteiros.
        NoAVL *sucessor = NULL;
        NoAVL *nova_dir = destacar_minimo(raiz->sad, &sucessor);
        sucessor->sae = raiz->sae;
        sucessor->sad = nova_dir;
        free(raiz->dado);
        free(raiz);
        raiz = sucessor;
    }

    return balancear(raiz);
}

// ---------------- consultas (percurso em-ordem: saem ordenadas por UC) ----------------

static const char *nome_tipo(int tipo) {
    switch (tipo) {
        case INST_RESIDENCIAL:       return "Residencial";
        case INST_COMERCIAL:         return "Comercial";
        case INST_INDUSTRIAL:        return "Industrial";
        case INST_SERVICO_ESSENCIAL: return "Servico essencial";
        default:                     return "Desconhecido";
    }
}

static void imprimir_instalacao(const Instalacao *inst) {
    printf("UC %d | %-30s | %-17s | %s\n",
           inst->uc, inst->titular, nome_tipo(inst->tipo),
           inst->status == STATUS_SEM_ENERGIA ? "SEM energia" : "Com energia");
}

// 15) Lista todas as instalacoes (em ordem de UC)
void avl_listar_todas(NoAVL *raiz) {
    if (raiz == NULL) {
        return;
    }
    avl_listar_todas(raiz->sae);
    imprimir_instalacao(raiz->dado);
    avl_listar_todas(raiz->sad);
}

// 16) Lista apenas as instalacoes sem energia
void avl_listar_sem_energia(NoAVL *raiz) {
    if (raiz == NULL) {
        return;
    }
    avl_listar_sem_energia(raiz->sae);
    if (raiz->dado->status == STATUS_SEM_ENERGIA) {
        imprimir_instalacao(raiz->dado);
    }
    avl_listar_sem_energia(raiz->sad);
}

// 17) Conta quantas instalacoes estao sem energia
int avl_contar_sem_energia(NoAVL *raiz) {
    if (raiz == NULL) {
        return 0;
    }

    int propria = 0;
    if (raiz->dado->status == STATUS_SEM_ENERGIA) {
        propria = 1;
    } else {
        propria = 0;
    }

    return propria + avl_contar_sem_energia(raiz->sae) + avl_contar_sem_energia(raiz->sad);
}
// 18) Lista as instalacoes de um tipo
void avl_listar_por_tipo(NoAVL *raiz, int tipo) {
    if (raiz == NULL) {
        return;
    }
    avl_listar_por_tipo(raiz->sae, tipo);
    if (raiz->dado->tipo == tipo) {
        imprimir_instalacao(raiz->dado);
    }
    avl_listar_por_tipo(raiz->sad, tipo);
}

// 19) Libera a arvore inteira (pos-ordem: filhos antes do pai) e as instalacoes
void avl_liberar(NoAVL *raiz) {
    if (raiz == NULL) {
        return;
    }
    avl_liberar(raiz->sae);
    avl_liberar(raiz->sad);
    free(raiz->dado);   //#
    free(raiz);
}
