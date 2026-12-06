#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "equipes.h"

static void fila_iniciar(FilaEquipes *f) {
    f->inicio = NULL;
    f->fim = NULL;
    f->qtd = 0;
}

// Retorna a fila certa pro tipo da equipe (evita repetir if/else no resto do arquivo)
static FilaEquipes *fila_do_tipo(Equipes *e, int tipo) {
    if (tipo == EQUIPE_LINHA_VIVA) {
        return &e->linha_viva;
    }
    if (tipo == EQUIPE_REDE) {
        return &e->rede;
    }
    return NULL;
}

// Encaixa o no ja existente no fim da fila, sem dar malloc
static void fila_enfileirar(FilaEquipes *f, NoEquipe *no) {
    no->prox = NULL;
    if (f->fim == NULL) {
        f->inicio = no;
        f->fim = no;
    } else {
        f->fim->prox = no;
        f->fim = no;
    }
    f->qtd++;
}

// Serve tanto pras filas quanto pra lista em atendimento, ja que todas usam prox
static NoEquipe *buscar_na_lista(NoEquipe *inicio, const char *nome) {
    NoEquipe *atual = inicio;
    while (atual != NULL) {
        if (strcmp(atual->dado->nome, nome) == 0) {
            return atual;
        }
        atual = atual->prox;
    }
    return NULL;
}

void equipes_iniciar(Equipes *e) {
    fila_iniciar(&e->linha_viva);
    fila_iniciar(&e->rede);
    e->pFirst = NULL;
}

// Checa os tres lugares porque a equipe pode estar livre ou ja na rua
NoEquipe *equipes_buscar_por_nome(Equipes *e, const char *nome) {
    if (nome == NULL) {
        return NULL;
    }

    NoEquipe *achou = buscar_na_lista(e->linha_viva.inicio, nome);
    if (achou != NULL) {
        return achou;
    }

    achou = buscar_na_lista(e->rede.inicio, nome);
    if (achou != NULL) {
        return achou;
    }

    return buscar_na_lista(e->pFirst, nome);
}

// Retorna 1 se cadastrou; se der 0, quem chamou ainda e dono de 'eq'
int equipes_cadastrar(Equipes *e, Equipe *eq) {
    if (eq == NULL) {
        return 0;
    }

    FilaEquipes *fila = fila_do_tipo(e, eq->tipo);
    if (fila == NULL) {
        return 0;
    }

    if (equipes_buscar_por_nome(e, eq->nome) != NULL) {
        return 0;
    }

    // No alocado uma unica vez e reaproveitado sempre que a equipe mudar de status
    NoEquipe *novo = malloc(sizeof(NoEquipe));
    if (novo == NULL) {
        return 0;
    }

    eq->status = EQUIPE_DISPONIVEL;
    eq->chamado_atual = NULL;
    novo->dado = eq;
    novo->prox = NULL;

    fila_enfileirar(fila, novo);
    return 1;
}

// Tira da frente da fila quem esta livre ha mais tempo (sem dar free)
NoEquipe *equipes_retirar_disponivel(Equipes *e, int tipo) {
    FilaEquipes *fila = fila_do_tipo(e, tipo);
    if (fila == NULL || fila->inicio == NULL) {
        return NULL;
    }

    NoEquipe *no = fila->inicio;
    fila->inicio = no->prox;

    // Se a fila esvaziou, fim tambem precisa virar NULL
    if (fila->inicio == NULL) {
        fila->fim = NULL;
    }

    fila->qtd--;
    no->prox = NULL;
    return no;
}

// Entra no inicio da lista de atendimento (O(1), a ordem aqui nao importa)
void equipes_colocar_em_atendimento(Equipes *e, NoEquipe *no) {
    if (no == NULL) {
        return;
    }

    no->dado->status = EQUIPE_EM_ATENDIMENTO;
    no->prox = e->pFirst;
    e->pFirst = no;
}

// Desengata a equipe da lista em atendimento sem liberar memoria
NoEquipe *equipes_retirar_em_atendimento(Equipes *e, NoEquipe *no) {
    if (no == NULL || e->pFirst == NULL) {
        return NULL;
    }

    NoEquipe *ant = NULL;
    NoEquipe *atual = e->pFirst;

    while (atual != NULL && atual != no) {
        ant = atual;
        atual = atual->prox;
    }

    if (atual == NULL) {
        return NULL;
    }

    if (ant == NULL) {
        e->pFirst = atual->prox;
    } else {
        ant->prox = atual->prox;
    }

    atual->prox = NULL;
    return atual;
}

// Devolve o mesmo no para o fim da fila do seu tipo (volta pro final da vez)
void equipes_devolver_disponivel(Equipes *e, NoEquipe *no) {
    if (no == NULL) {
        return;
    }

    FilaEquipes *fila = fila_do_tipo(e, no->dado->tipo);
    if (fila == NULL) {
        return;
    }

    no->dado->status = EQUIPE_DISPONIVEL;
    no->dado->chamado_atual = NULL;
    fila_enfileirar(fila, no);
}

static const char *nome_tipo_equipe(int tipo) {
    if (tipo == EQUIPE_LINHA_VIVA) {
        return "Linha viva";
    }
    if (tipo == EQUIPE_REDE) {
        return "Rede";
    }
    return "Desconhecido";
}

static void listar_fila(const FilaEquipes *f, const char *titulo) {
    printf("%s (%d):\n", titulo, f->qtd);
    if (f->inicio == NULL) {
        printf("  (nenhuma)\n");
        return;
    }

    NoEquipe *atual = f->inicio;
    while (atual != NULL) {
        printf("  - %s\n", atual->dado->nome);
        atual = atual->prox;
    }
}

void equipes_listar_disponiveis(Equipes *e) {
    listar_fila(&e->linha_viva, "Linha viva disponiveis");
    listar_fila(&e->rede, "Rede disponiveis");
}

void equipes_listar_em_atendimento(Equipes *e) {
    if (e->pFirst == NULL) {
        printf("Nenhuma equipe em atendimento.\n");
        return;
    }

    NoEquipe *atual = e->pFirst;
    while (atual != NULL) {
        Equipe *eq = atual->dado;
        if (eq->chamado_atual != NULL && eq->chamado_atual->dado != NULL) {
            Chamado *ch = eq->chamado_atual->dado;
            printf("%-20s | %-10s | UC %d (urgencia %d, chegada #%d)\n",
                   eq->nome, nome_tipo_equipe(eq->tipo),
                   ch->uc_instalacao, ch->urgencia, ch->ordem_chegada);
        } else {
            printf("%-20s | %-10s | sem chamado vinculado\n",
                   eq->nome, nome_tipo_equipe(eq->tipo));
        }
        atual = atual->prox;
    }
}

// Libera qualquer corrente de NoEquipe (fila ou lista)
static void liberar_lista(NoEquipe *inicio) {
    NoEquipe *atual = inicio;
    while (atual != NULL) {
        NoEquipe *prox = atual->prox;

        // Se o programa fechar com uma equipe ainda na rua, libera o chamado junto
        if (atual->dado != NULL) {
            if (atual->dado->chamado_atual != NULL) {
                free(atual->dado->chamado_atual->dado);
                free(atual->dado->chamado_atual);
            }
            free(atual->dado);
        }
        free(atual);
        atual = prox;
    }
}

void equipes_liberar(Equipes *e) {
    liberar_lista(e->linha_viva.inicio);
    liberar_lista(e->rede.inicio);
    liberar_lista(e->pFirst);
    equipes_iniciar(e);
}