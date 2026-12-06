#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "despacho.h"

static Equipe *nova_equipe(const char *nome, int tipo) {
    Equipe *eq = calloc(1, sizeof(Equipe));
    strncpy(eq->nome, nome, 49);
    eq->tipo = tipo;
    return eq;
}

int main(void) {
    NoAVL *raiz = NULL;
    int ok;
    Central central;
    Equipes equipes;
    Historico hist;
    central_iniciar(&central);
    equipes_iniciar(&equipes);
    hist_iniciar(&hist);

    for (int uc = 1; uc <= 4; uc++) {
        raiz = avl_inserir(raiz, criar_instalacao(uc, "Cliente", INST_RESIDENCIAL), &ok);
    }
    equipes_cadastrar(&equipes, nova_equipe("R-01", EQUIPE_REDE));
    equipes_cadastrar(&equipes, nova_equipe("R-02", EQUIPE_REDE));

    central_abrir_chamado(&central, raiz, 1, CHAMADO_FALTA_ENERGIA, NULL);
    central_abrir_chamado(&central, raiz, 2, CHAMADO_POSTE_DANIFICADO, NULL);
    central_abrir_chamado(&central, raiz, 3, CHAMADO_TRANSFORMADOR, NULL);
    central_abrir_chamado(&central, raiz, 4, CHAMADO_FALTA_ENERGIA, NULL);
    printf("Sem energia: %d\n", avl_contar_sem_energia(raiz));

    despachar_proximo(&central, &equipes, NULL, NULL);   // R-01 -> UC 1
    despachar_proximo(&central, &equipes, NULL, NULL);   // R-02 -> UC 2

    printf("Cancelar UC 4: %d\n", central_cancelar_chamado(&central, raiz, &hist, 4));
    printf("Cancelar UC 4 de novo: %d\n", central_cancelar_chamado(&central, raiz, &hist, 4));
    printf("Sem energia: %d\n", avl_contar_sem_energia(raiz));

    printf("Encerrar R-02: %d\n", encerrar_atendimento(&equipes, raiz, &hist, "R-02", NULL));
    printf("Encerrar R-02 de novo: %d\n", encerrar_atendimento(&equipes, raiz, &hist, "R-02", NULL));
    printf("Encerrar XX: %d\n", encerrar_atendimento(&equipes, raiz, &hist, "XX", NULL));
    printf("Encerrar R-01: %d\n", encerrar_atendimento(&equipes, raiz, &hist, "R-01", NULL));
    printf("Sem energia: %d\n", avl_contar_sem_energia(raiz));

    printf("--- equipes disponiveis (R-02 terminou primeiro) ---\n");
    equipes_listar_disponiveis(&equipes);

    printf("--- proximo despacho ---\n");
    NoChamado *ch = NULL;
    NoEquipe *eq = NULL;
    if (despachar_proximo(&central, &equipes, &ch, &eq) == DESPACHO_OK) {
        printf("%s -> UC %d\n", eq->dado->nome, ch->dado->uc_instalacao);
    }

    hist_mostrar_pagina(&hist);

    hist_liberar(&hist);
    equipes_liberar(&equipes);   // libera tambem o chamado da equipe que ainda esta em campo
    central_liberar(&central);
    avl_liberar(raiz);
    return 0;
}