#ifndef MODELO_H
#define MODELO_H

// tipos de instalacao (em numeros para ficar mais facil)
#define INST_RESIDENCIAL       0
#define INST_COMERCIAL         1
#define INST_INDUSTRIAL        2
#define INST_SERVICO_ESSENCIAL 3

// status de energia
#define STATUS_COM_ENERGIA     0
#define STATUS_SEM_ENERGIA     1

typedef struct {
    int uc;
    char titular[100];
    int tipo;
    int status;
} Instalacao;

// Tipos de chamado
#define CHAMADO_FIO_CAIDO        0
#define CHAMADO_POSTE_DANIFICADO 1
#define CHAMADO_TRANSFORMADOR    2
#define CHAMADO_FALTA_ENERGIA    3

// Nivel de urgência (quanto menor o número, mais urgente)
#define URGENCIA_RISCO_VIDA        1
#define URGENCIA_SERVICO_ESSENCIAL 2
#define URGENCIA_DEMAIS_CASOS      3

// Status do chamado
#define CHAMADO_ABERTO         0
#define CHAMADO_EM_ATENDIMENTO 1
#define CHAMADO_CONCLUIDO      2
#define CHAMADO_CANCELADO      3

typedef struct {
    int uc_instalacao;
    int tipo;
    int urgencia;
    int ordem_chegada;
    char nome_equipe[50];
    int status;
} Chamado;

// Tipos de equipe
#define EQUIPE_LINHA_VIVA 0
#define EQUIPE_REDE       1

// Status da equipe
#define EQUIPE_DISPONIVEL     0
#define EQUIPE_EM_ATENDIMENTO 1

// Nó (caixa) que carrega um Chamado entre Central, Equipe e Histórico
typedef struct NoChamado {
    Chamado *dado;
    struct NoChamado *ant;
    struct NoChamado *prox;
} NoChamado;

typedef struct {
    char nome[50];
    int tipo;
    int status;
    NoChamado *chamado_atual;
} Equipe;

// Nó (caixa) que carrega uma Equipe entre Fila de Disponíveis e Lista Em Atendimento
typedef struct NoEquipe {
    Equipe *dado;
    struct NoEquipe *prox;
} NoEquipe;


#endif