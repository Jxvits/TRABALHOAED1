#ifndef CENTRAL_H
#define CENTRAL_H

#include "modelo.h"
#include "avl_instalacoes.h"
#include "heap.h"
#include "historico.h"

// Camada do Modulo 2: junta a AVL (Modulo 1) com o Min-Heap (fila de chamados)

// Resultados de central_abrir_chamado
#define ABERTURA_OK              0
#define ABERTURA_UC_INEXISTENTE  1
#define ABERTURA_DUPLICADO       2
#define ABERTURA_SEM_MEMORIA     3

typedef struct {
    Heap fila;          // chamados abertos, aguardando despacho
    int ultima_ordem;   // ultima senha emitida (ordem_chegada)
} Central;

void central_iniciar(Central *c);

// Abre um chamado para a UC. Se 'ordem' nao for NULL, recebe a senha do chamado.
int central_abrir_chamado(Central *c, NoAVL *raiz, int uc, int tipo, int *ordem);

// Cancela o chamado ABERTO da UC: a instalacao volta a ter energia e o chamado vai para o
// Historico. Devolve 1 se cancelou, 0 se nao havia chamado aberto dessa UC.
int central_cancelar_chamado(Central *c, NoAVL *raiz, Historico *h, int uc);

NoChamado *central_proximo(Central *c);          // so consulta (nao remove)
NoChamado *central_retirar_proximo(Central *c);  // remove da Central (para despachar)
void central_listar(Central *c);
void central_liberar(Central *c);                // libera so o que ainda esta na Central

#endif