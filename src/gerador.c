#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "modelo.h"

static const char *NOMES[] = {
    "Ana", "Bruno", "Carla", "Diego", "Elena",
    "Fabio", "Gabriela", "Henrique", "Isabela", "Joao",
    "Lucas", "Maria", "Nicolas", "Olivia", "Pedro",
    "Rafael", "Sofia", "Tiago", "Vitoria", "Yasmin"
};

static const char *SOBRENOMES[] = {
    "Silva", "Santos", "Oliveira", "Souza", "Pereira",
    "Costa", "Rodrigues", "Almeida", "Nascimento", "Lima",
    "Araujo", "Fernandes", "Carvalho", "Gomes", "Martins",
    "Rocha", "Ribeiro", "Alves", "Monteiro", "Mendes"
};

static const char *ESSENCIAIS[] = {
    "Hospital Municipal", "UPA Central", "Posto de Saude",
    "Corpo de Bombeiros", "Estacao de Agua", "Pronto Socorro",
    "Clinica de Dialise", "Centro de Hemoterapia"
};

static const char *COMERCIAIS[] = {
    "Padaria", "Mercado", "Farmacia", "Restaurante",
    "Oficina", "Cafeteria", "Livraria", "Loja"
};

static const char *INDUSTRIAIS[] = {
    "Metalurgica", "Fabrica Textil", "Frigorifico",
    "Madeireira", "Usina", "Ceramica"
};

static void limpar_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

static int ler_nao_negativo(const char *msg) {
    int valor;
    printf("%s", msg);
    while (scanf("%d", &valor) != 1 || valor < 0) {
        limpar_buffer();
        printf("Valor invalido. Digite um numero >= 0: ");
    }
    limpar_buffer();
    return valor;
}

// Distribuicao mais proxima da realidade de uma cidade
static int sortear_tipo_instalacao(void) {
    int r = rand() % 100;
    if (r < 65) return INST_RESIDENCIAL;        // 65%
    if (r < 85) return INST_COMERCIAL;          // 20%
    if (r < 95) return INST_INDUSTRIAL;         // 10%
    return INST_SERVICO_ESSENCIAL;              // 5%
}

static int sortear_tipo_chamado(void) {
    int r = rand() % 100;
    if (r < 15) return CHAMADO_FIO_CAIDO;        // 15%
    if (r < 30) return CHAMADO_POSTE_DANIFICADO; // 15%
    if (r < 50) return CHAMADO_TRANSFORMADOR;    // 20%
    return CHAMADO_FALTA_ENERGIA;                // 50%
}

static void gerar_nome_titular(int tipo, int uc, char *dest, size_t tam) {
    int n_nomes = (int)(sizeof(NOMES) / sizeof(NOMES[0]));
    int n_sobr  = (int)(sizeof(SOBRENOMES) / sizeof(SOBRENOMES[0]));

    if (tipo == INST_RESIDENCIAL) {
        snprintf(dest, tam, "%s %s",
                 NOMES[rand() % n_nomes], SOBRENOMES[rand() % n_sobr]);
    } else if (tipo == INST_COMERCIAL) {
        int n = (int)(sizeof(COMERCIAIS) / sizeof(COMERCIAIS[0]));
        snprintf(dest, tam, "%s %s",
                 COMERCIAIS[rand() % n], SOBRENOMES[rand() % n_sobr]);
    } else if (tipo == INST_INDUSTRIAL) {
        int n = (int)(sizeof(INDUSTRIAIS) / sizeof(INDUSTRIAIS[0]));
        snprintf(dest, tam, "%s %s #%d",
                 INDUSTRIAIS[rand() % n], SOBRENOMES[rand() % n_sobr], uc);
    } else {
        int n = (int)(sizeof(ESSENCIAIS) / sizeof(ESSENCIAIS[0]));
        snprintf(dest, tam, "%s #%d", ESSENCIAIS[rand() % n], uc);
    }
}

static int gerar_instalacoes(const char *caminho, int qtd) {
    FILE *f = fopen(caminho, "w");
    if (f == NULL) {
        perror("Erro ao criar instalacoes.txt");
        return 0;
    }

    char titular[100];
    // UCs em ordem crescente (1..N) testam o autobalanceamento da AVL
    for (int uc = 1; uc <= qtd; uc++) {
        int tipo = sortear_tipo_instalacao();
        gerar_nome_titular(tipo, uc, titular, sizeof(titular));
        fprintf(f, "%d;%d;%s\n", uc, tipo, titular);
    }

    fclose(f);
    return 1;
}

static int gerar_equipes(const char *caminho, int qtd) {
    FILE *f = fopen(caminho, "w");
    if (f == NULL) {
        perror("Erro ao criar equipes.txt");
        return 0;
    }

    // Cerca de 1/3 Linha Viva (minimo 1 se qtd > 0) e o resto Rede
    int qtd_lv = qtd / 3;
    if (qtd_lv < 1 && qtd > 0) {
        qtd_lv = 1;
    }

    for (int i = 1; i <= qtd_lv; i++) {
        fprintf(f, "%d;Linha Viva %02d\n", EQUIPE_LINHA_VIVA, i);
    }
    for (int i = 1; i <= qtd - qtd_lv; i++) {
        fprintf(f, "%d;Rede %02d\n", EQUIPE_REDE, i);
    }

    fclose(f);
    return 1;
}

static int gerar_chamados(const char *caminho, int qtd_inst, int qtd_chamados) {
    FILE *f = fopen(caminho, "w");
    if (f == NULL) {
        perror("Erro ao criar chamados.txt");
        return 0;
    }

    if (qtd_chamados == 0 || qtd_inst == 0) {
        fclose(f);
        return 1;
    }

    if (qtd_chamados > qtd_inst) {
        qtd_chamados = qtd_inst;
    }

    // Embaralha as UCs para nao gerar dois chamados para a mesma instalacao
    int *ucs = malloc((size_t)qtd_inst * sizeof(int));
    if (ucs == NULL) {
        printf("Sem memoria para gerar chamados.\n");
        fclose(f);
        return 0;
    }

    for (int i = 0; i < qtd_inst; i++) {
        ucs[i] = i + 1;
    }

    for (int i = 0; i < qtd_chamados; i++) {
        int j = i + rand() % (qtd_inst - i);
        int tmp = ucs[i];
        ucs[i] = ucs[j];
        ucs[j] = tmp;
    }

    for (int i = 0; i < qtd_chamados; i++) {
        int tipo = sortear_tipo_chamado();
        fprintf(f, "%d;%d\n", ucs[i], tipo);
    }

    free(ucs);
    fclose(f);
    return 1;
}

int main(int argc, char *argv[]) {
    int qtd_inst, qtd_equipes, qtd_chamados;

    if (argc >= 4) {
        qtd_inst     = atoi(argv[1]);
        qtd_equipes  = atoi(argv[2]);
        qtd_chamados = atoi(argv[3]);
    } else {
        printf("=== GERADOR DE DADOS FICTICIOS ===\n");
        qtd_inst     = ler_nao_negativo("Quantidade de instalacoes: ");
        qtd_equipes  = ler_nao_negativo("Quantidade de equipes: ");
        qtd_chamados = ler_nao_negativo("Quantidade de chamados: ");
    }

    if (qtd_inst < 0 || qtd_equipes < 0 || qtd_chamados < 0) {
        printf("Uso: %s [qtd_instalacoes] [qtd_equipes] [qtd_chamados]\n", argv[0]);
        return 1;
    }

    if (qtd_chamados > qtd_inst) {
        printf("Aviso: chamados ajustados para %d (limite de UCs).\n", qtd_inst);
        qtd_chamados = qtd_inst;
    }

    srand((unsigned int)time(NULL));

    if (!gerar_instalacoes("instalacoes.txt", qtd_inst)) return 1;
    if (!gerar_equipes("equipes.txt", qtd_equipes))      return 1;
    if (!gerar_chamados("chamados.txt", qtd_inst, qtd_chamados)) return 1;

    printf("\nArquivos gerados com sucesso:\n");
    printf("  instalacoes.txt (%d registros)\n", qtd_inst);
    printf("  equipes.txt     (%d registros)\n", qtd_equipes);
    printf("  chamados.txt    (%d registros)\n", qtd_chamados);
    return 0;
}