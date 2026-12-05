#ifndef EQUIPES_H
#define EQUIPES_H

#include "modelo.h"

// Modulo 3: duas Filas (disponiveis) + Lista Simples (em atendimento)
typedef struct {
    NoEquipe *inicio;
    NoEquipe *fim;
    int qtd;
} FilaEquipes;

typedef struct {
    FilaEquipes linha_viva;
    FilaEquipes rede;
    NoEquipe *pFirst;       // lista simples: equipes em atendimento
} Equipes;

void equipes_iniciar(Equipes *e);
int  equipes_cadastrar(Equipes *e, Equipe *eq);                    // nome unico
NoEquipe *equipes_retirar_disponivel(Equipes *e, int tipo);        // desenfileira
void equipes_colocar_em_atendimento(Equipes *e, NoEquipe *no);
NoEquipe *equipes_retirar_em_atendimento(Equipes *e, NoEquipe *no);// remove da lista simples
void equipes_devolver_disponivel(Equipes *e, NoEquipe *no);        // enfileira no fim
NoEquipe *equipes_buscar_por_nome(Equipes *e, const char *nome);
void equipes_listar_disponiveis(Equipes *e);
void equipes_listar_em_atendimento(Equipes *e);
void equipes_liberar(Equipes *e);

#endif
