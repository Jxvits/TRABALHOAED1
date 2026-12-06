#ifndef HISTORICO_H
#define HISTORICO_H

#include "modelo.h"

// Modulo 4: Lista Duplamente Encadeada de NoChamado (concluidos e cancelados)
// Os mais recentes ficam no INICIO da lista (pagina 1 = ultimos encerrados).
#define TAM_PAGINA 5

typedef struct {
    NoChamado *inicio;          // chamado mais recente
    NoChamado *fim;             // chamado mais antigo
    int qtd;
    NoChamado *pagina_atual;    // primeiro no da pagina que esta sendo exibida
    int numero_pagina;          // 1, 2, 3... (so para mostrar ao operador)
} Historico;

void hist_iniciar(Historico *h);
void hist_inserir(Historico *h, NoChamado *no);      // O(1); volta a exibicao para a pagina 1

// Navegacao em paginas de 5. Devolvem 1 se mudou de pagina, 0 se nao havia para onde ir.
void hist_mostrar_pagina(Historico *h);
int  hist_proxima_pagina(Historico *h);
int  hist_pagina_anterior(Historico *h);
void hist_primeira_pagina(Historico *h);

// Consultas estrategicas
void hist_consulta_por_equipe(Historico *h, const char *nome);
void hist_consulta_por_uc(Historico *h, int uc);
void hist_consulta_cancelados(Historico *h);
void hist_consulta_por_tipo(Historico *h, int tipo);

void hist_liberar(Historico *h);                     // libera nos e chamados
#endif