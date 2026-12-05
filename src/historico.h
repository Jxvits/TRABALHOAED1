#ifndef HISTORICO_H
#define HISTORICO_H

#include "modelo.h"

// Modulo 4: Lista Duplamente Encadeada de NoChamado (concluidos e cancelados)
#define TAM_PAGINA 5

typedef struct {
    NoChamado *inicio;
    NoChamado *fim;
    int qtd;
    NoChamado *pagina_atual;    // primeiro no da pagina exibida
} Historico;

void hist_iniciar(Historico *h);
void hist_inserir(Historico *h, NoChamado *no);     // O(1), no fim
void hist_mostrar_pagina(Historico *h);
void hist_proxima_pagina(Historico *h);
void hist_pagina_anterior(Historico *h);
void hist_consulta_por_equipe(Historico *h, const char *nome);
void hist_consulta_por_uc(Historico *h, int uc);
void hist_consulta_cancelados(Historico *h);
void hist_consulta_por_tipo(Historico *h, int tipo);
void hist_liberar(Historico *h);                    // libera nos e chamados

#endif
