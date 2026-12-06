#ifndef DESPACHO_H
#define DESPACHO_H

#include "modelo.h"
#include "central.h"
#include "equipes.h"
#include "avl_instalacoes.h"
#include "historico.h"

// Camada do Modulo 3: liga a Central (heap) as Equipes (filas + lista)

// Resultados de despachar_proximo
#define DESPACHO_OK          0
#define DESPACHO_SEM_CHAMADO 1   // Central vazia
#define DESPACHO_SEM_EQUIPE  2   // nenhum chamado pode ser atendido agora; todos continuam na Central

// Qual tipo de equipe o chamado exige (regra de negocio num unico lugar)
int tipo_equipe_necessaria(int tipo_chamado);

// Despacha o chamado mais urgente que tenha equipe do tipo exigido livre. Se 'chamado'/'equipe' nao forem NULL, recebem os nos usados.
int despachar_proximo(Central *c, Equipes *e, NoChamado **chamado, NoEquipe **equipe);

// Resultados de encerrar_atendimento
#define ENCERRAMENTO_OK                 0
#define ENCERRAMENTO_EQUIPE_INEXISTENTE 1
#define ENCERRAMENTO_EQUIPE_LIVRE       2   // a equipe nao esta atendendo nenhum chamado

// A equipe avisou que terminou: chamado concluido -> Historico, instalacao volta a ter
// energia, equipe volta ao FIM da fila de disponiveis. 'encerrado' (opcional) recebe o no.
int encerrar_atendimento(Equipes *e, NoAVL *raiz, Historico *h, const char *nome_equipe,
                         NoChamado **encerrado);

// Consultas do Modulo 3
NoEquipe *equipe_que_atende_uc(Equipes *e, int uc);   // NULL se ninguem atende essa UC
void consultar_equipe_por_nome(Equipes *e, const char *nome);

#endif