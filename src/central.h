#ifndef CENTRAL_H
#define CENTRAL_H

#include "modelo.h"
#include "avl_instalacoes.h"
#include "heap.h"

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

// Cancela o chamado ABERTO da UC. Devolve o no (para ir ao Historico) ou NULL.
NoChamado *central_cancelar_chamado(Central *c, NoAVL *raiz, int uc);

NoChamado *central_proximo(Central *c);          // so consulta (nao remove)
NoChamado *central_retirar_proximo(Central *c);  // remove da Central (para despachar)
void central_listar(Central *c);
void central_liberar(Central *c);                // libera so o que ainda esta na Central

#endif