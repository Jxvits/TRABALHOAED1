#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "central.h"

// 1) Prepara a Central vazia
void central_iniciar(Central *c) {
    heap_iniciar(&c->fila);
    c->ultima_ordem = 0;
}

// 2) Define a faixa de urgencia (tabela do enunciado)
static int calcular_urgencia(int tipo_chamado, const Instalacao *inst) {
    if (tipo_chamado == CHAMADO_FIO_CAIDO) {
        return URGENCIA_RISCO_VIDA;
    }
    if (inst->tipo == INST_SERVICO_ESSENCIAL) {
        return URGENCIA_SERVICO_ESSENCIAL;
    }
    return URGENCIA_DEMAIS_CASOS;
}

// 3) Abre um chamado. Cada entidade sofre malloc UMA vez: Chamado e NoChamado.
int central_abrir_chamado(Central *c, NoAVL *raiz, int uc, int tipo, int *ordem) {
    NoAVL *no_inst = avl_buscar(raiz, uc);
    if (no_inst == NULL) {
        return ABERTURA_UC_INEXISTENTE;
    }

    Instalacao *inst = no_inst->dado;
    if (inst->status == STATUS_SEM_ENERGIA) {   // ja existe chamado ativo
        return ABERTURA_DUPLICADO;
    }

    Chamado *chamado = malloc(sizeof(Chamado));
    NoChamado *no = malloc(sizeof(NoChamado));
    if (chamado == NULL || no == NULL) {
        free(chamado);
        free(no);
        return ABERTURA_SEM_MEMORIA;
    }

    chamado->uc_instalacao = uc;
    chamado->tipo = tipo;
    chamado->urgencia = calcular_urgencia(tipo, inst);
    chamado->ordem_chegada = c->ultima_ordem + 1;
    chamado->nome_equipe[0] = '\0';             // vazio ate o despacho
    chamado->status = CHAMADO_ABERTO;

    no->dado = chamado;
    no->ant = NULL;
    no->prox = NULL;

    if (!heap_inserir(&c->fila, no)) {
        free(chamado);
        free(no);
        return ABERTURA_SEM_MEMORIA;
    }

    c->ultima_ordem++;                          // so gasta a senha se deu certo
    inst->status = STATUS_SEM_ENERGIA;
    if (ordem != NULL) {
        *ordem = chamado->ordem_chegada;
    }
    return ABERTURA_OK;
}

// 4) Cancela um chamado que ainda esta na Central e o manda para o Historico
int central_cancelar_chamado(Central *c, NoAVL *raiz, Historico *h, int uc) {
    NoChamado *no = heap_remover_por_uc(&c->fila, uc);
    if (no == NULL) {
        return 0;                               // nao ha chamado aberto dessa UC
    }

    no->dado->status = CHAMADO_CANCELADO;

    NoAVL *no_inst = avl_buscar(raiz, uc);
    if (no_inst != NULL) {
        no_inst->dado->status = STATUS_COM_ENERGIA;
    }

    hist_inserir(h, no);                        // o MESMO no vai para o Historico
    return 1;
}

NoChamado *central_proximo(Central *c) {
    return heap_topo(&c->fila);
}

NoChamado *central_retirar_proximo(Central *c) {
    return heap_remover_topo(&c->fila);
}

void central_listar(Central *c) {
    heap_listar(&c->fila);
}

void central_liberar(Central *c) {
    heap_liberar(&c->fila);
    c->ultima_ordem = 0;
}