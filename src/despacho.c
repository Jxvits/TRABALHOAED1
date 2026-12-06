#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "despacho.h"

// 1) Regra: fio caido (risco a vida) exige Linha viva; os demais, Rede.
int tipo_equipe_necessaria(int tipo_chamado) {
    if (tipo_chamado == CHAMADO_FIO_CAIDO) {
        return EQUIPE_LINHA_VIVA;
    }
    return EQUIPE_REDE;
}

// 2) Devolve para a Central os chamados que foram "pulados" (lista temporaria via prox).
//    Nao precisa de malloc: o vetor do heap ja tem espaco, pois eles acabaram de sair dele.
static void devolver_pulados(Central *c, NoChamado *pulados) {
    while (pulados != NULL) {
        NoChamado *prox = pulados->prox;
        pulados->prox = NULL;
        heap_inserir(&c->fila, pulados);
        pulados = prox;
    }
}

// 3) Despacha o chamado MAIS URGENTE QUE POSSA SER ATENDIDO agora.
//    Se o do topo exige um tipo de equipe sem ninguem livre, ele e "pulado" (continua na
//    Central, com a mesma urgencia e a mesma ordem de chegada) e tenta-se o proximo.
//    So MOVE ponteiros: o no do chamado vai da Central para a equipe; o no da equipe
//    vai da fila de disponiveis para a lista em atendimento.
int despachar_proximo(Central *c, Equipes *e, NoChamado **chamado, NoEquipe **equipe) {
    if (central_proximo(c) == NULL) {
        return DESPACHO_SEM_CHAMADO;
    }
    if (e->linha_viva.qtd == 0 && e->rede.qtd == 0) {
        return DESPACHO_SEM_EQUIPE;                       // atalho: ninguem livre
    }

    NoChamado *pulados = NULL;
    NoChamado *no_chamado = NULL;
    NoEquipe *no_equipe = NULL;

    while (central_proximo(c) != NULL) {
        int tipo = tipo_equipe_necessaria(central_proximo(c)->dado->tipo);
        no_equipe = equipes_retirar_disponivel(e, tipo);
        NoChamado *no = central_retirar_proximo(c);

        if (no_equipe != NULL) {                          // achou par: chamado + equipe
            no_chamado = no;
            break;
        }
        no->prox = pulados;                               // sem equipe do tipo: pula
        pulados = no;
    }

    devolver_pulados(c, pulados);

    if (no_chamado == NULL) {
        return DESPACHO_SEM_EQUIPE;
    }

    no_chamado->dado->status = CHAMADO_EM_ATENDIMENTO;
    strncpy(no_chamado->dado->nome_equipe, no_equipe->dado->nome, 49);
    no_chamado->dado->nome_equipe[49] = '\0';

    no_equipe->dado->chamado_atual = no_chamado;
    equipes_colocar_em_atendimento(e, no_equipe);

    if (chamado != NULL) {
        *chamado = no_chamado;
    }
    if (equipe != NULL) {
        *equipe = no_equipe;
    }
    return DESPACHO_OK;
}

// 4) Encerra o atendimento da equipe. So MOVE ponteiros:
//    o no do chamado vai da equipe para o Historico; o no da equipe vai da lista em
//    atendimento para o fim da fila de disponiveis.
int encerrar_atendimento(Equipes *e, NoAVL *raiz, Historico *h, const char *nome_equipe,
                         NoChamado **encerrado) {
    NoEquipe *no_equipe = equipes_buscar_por_nome(e, nome_equipe);
    if (no_equipe == NULL) {
        return ENCERRAMENTO_EQUIPE_INEXISTENTE;
    }

    NoChamado *no_chamado = no_equipe->dado->chamado_atual;
    if (no_equipe->dado->status != EQUIPE_EM_ATENDIMENTO || no_chamado == NULL) {
        return ENCERRAMENTO_EQUIPE_LIVRE;
    }

    equipes_retirar_em_atendimento(e, no_equipe);        // sai da lista em atendimento

    no_chamado->dado->status = CHAMADO_CONCLUIDO;

    NoAVL *no_inst = avl_buscar(raiz, no_chamado->dado->uc_instalacao);
    if (no_inst != NULL) {
        no_inst->dado->status = STATUS_COM_ENERGIA;      // a instalacao volta a ter energia
    }

    equipes_devolver_disponivel(e, no_equipe);           // zera chamado_atual e vai ao fim da fila
    hist_inserir(h, no_chamado);                         // o chamado vai para o Historico

    if (encerrado != NULL) {
        *encerrado = no_chamado;
    }
    return ENCERRAMENTO_OK;
}

// 5) Qual equipe atende o chamado da instalacao? (percorre so as equipes em atendimento)
NoEquipe *equipe_que_atende_uc(Equipes *e, int uc) {
    for (NoEquipe *no = e->pFirst; no != NULL; no = no->prox) {
        NoChamado *atual = no->dado->chamado_atual;
        if (atual != NULL && atual->dado->uc_instalacao == uc) {
            return no;
        }
    }
    return NULL;
}

// 6) Mostra os dados de uma equipe pelo nome
void consultar_equipe_por_nome(Equipes *e, const char *nome) {
    NoEquipe *no = equipes_buscar_por_nome(e, nome);
    if (no == NULL) {
        printf("Equipe \"%s\" nao encontrada.\n", nome);
        return;
    }

    Equipe *eq = no->dado;
    printf("%s | %s | ", eq->nome, eq->tipo == EQUIPE_LINHA_VIVA ? "Linha viva" : "Rede");
    if (eq->status == EQUIPE_DISPONIVEL) {
        printf("Disponivel\n");
    } else if (eq->chamado_atual != NULL) {
        printf("Em atendimento: UC %d (urgencia %d, chegada #%d)\n",
               eq->chamado_atual->dado->uc_instalacao,
               eq->chamado_atual->dado->urgencia,
               eq->chamado_atual->dado->ordem_chegada);
    } else {
        printf("Em atendimento\n");
    }
}