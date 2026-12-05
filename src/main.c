#include <stdio.h>
#include <stdlib.h>
#include "central.h"

static const char *msg(int r) {
    switch (r) {
        case ABERTURA_OK:             return "chamado aberto";
        case ABERTURA_UC_INEXISTENTE: return "UC nao cadastrada";
        case ABERTURA_DUPLICADO:      return "ja existe chamado para esta UC";
        default:                      return "sem memoria";
    }
}

static void abrir(Central *c, NoAVL *raiz, int uc, int tipo) {
    int ordem = 0;
    int r = central_abrir_chamado(c, raiz, uc, tipo, &ordem);
    if (r == ABERTURA_OK) {
        printf("UC %d: %s (senha #%d)\n", uc, msg(r), ordem);
    } else {
        printf("UC %d: %s\n", uc, msg(r));
    }
}

int main(void) {
    NoAVL *raiz = NULL;
    int ok;
    Central central;
    central_iniciar(&central);

    raiz = avl_inserir(raiz, criar_instalacao(1, "Maria Silva", INST_RESIDENCIAL), &ok);
    raiz = avl_inserir(raiz, criar_instalacao(2, "Hospital Fulano", INST_SERVICO_ESSENCIAL), &ok);
    raiz = avl_inserir(raiz, criar_instalacao(3, "Padaria Sol", INST_COMERCIAL), &ok);

    abrir(&central, raiz, 1, CHAMADO_FALTA_ENERGIA);
    abrir(&central, raiz, 2, CHAMADO_TRANSFORMADOR);
    abrir(&central, raiz, 3, CHAMADO_FIO_CAIDO);
    abrir(&central, raiz, 1, CHAMADO_POSTE_DANIFICADO);   // duplicado
    abrir(&central, raiz, 99, CHAMADO_FALTA_ENERGIA);     // nao existe

    printf("--- fila ---\n");
    central_listar(&central);
    printf("Instalacoes sem energia: %d\n", avl_contar_sem_energia(raiz));

    NoChamado *cancelado = central_cancelar_chamado(&central, raiz, 3);
    printf("--- cancelou UC 3: %s ---\n", cancelado ? "sim" : "nao");
    free(cancelado->dado);   // provisorio: no Passo 7 ele vai para o Historico
    free(cancelado);

    central_listar(&central);
    printf("Instalacoes sem energia: %d\n", avl_contar_sem_energia(raiz));

    central_liberar(&central);
    avl_liberar(raiz);
    return 0;
}