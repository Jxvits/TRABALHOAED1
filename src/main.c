#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "avl_instalacoes.h"
#include "central.h"
#include "equipes.h"
#include "despacho.h"
#include "historico.h"

// ---------------------------------------------------------------
// Leitura segura (evita lixo no buffer do teclado com scanf)
// ---------------------------------------------------------------

static void limpar_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

static int ler_int(const char *msg) {
    int valor;
    printf("%s", msg);
    while (scanf("%d", &valor) != 1) {
        limpar_buffer();
        printf("Entrada invalida. Digite um numero: ");
    }
    limpar_buffer();
    return valor;
}

static void ler_texto(const char *msg, char *dest, size_t tam) {
    printf("%s", msg);
    if (fgets(dest, (int)tam, stdin) != NULL) {
        dest[strcspn(dest, "\r\n")] = '\0';
    } else if (tam > 0) {
        dest[0] = '\0';
    }
}

static int ler_tipo_instalacao(void) {
    int tipo;
    do {
        printf("Tipo (0-Residencial, 1-Comercial, 2-Industrial, 3-Servico essencial): ");
        tipo = ler_int("");
    } while (tipo < INST_RESIDENCIAL || tipo > INST_SERVICO_ESSENCIAL);
    return tipo;
}

static int ler_tipo_chamado(void) {
    int tipo;
    do {
        printf("Tipo (0-Fio caido, 1-Poste danificado, 2-Transformador, 3-Falta de energia): ");
        tipo = ler_int("");
    } while (tipo < CHAMADO_FIO_CAIDO || tipo > CHAMADO_FALTA_ENERGIA);
    return tipo;
}

static int ler_tipo_equipe(void) {
    int tipo;
    do {
        printf("Tipo da equipe (0-Linha viva, 1-Rede): ");
        tipo = ler_int("");
    } while (tipo != EQUIPE_LINHA_VIVA && tipo != EQUIPE_REDE);
    return tipo;
}

static Equipe *criar_equipe(const char *nome, int tipo) {
    Equipe *eq = malloc(sizeof(Equipe));
    if (eq == NULL) {
        return NULL;
    }
    strncpy(eq->nome, nome, 49);
    eq->nome[49] = '\0';
    eq->tipo = tipo;
    eq->status = EQUIPE_DISPONIVEL;
    eq->chamado_atual = NULL;
    return eq;
}

// ---------------------------------------------------------------
// Submenu 1: Instalacoes (AVL)
// ---------------------------------------------------------------

static void menu_instalacoes(NoAVL **raiz) {
    int op;
    do {
        printf("\n=== INSTALACOES (AVL) ===\n");
        printf("1. Cadastrar instalacao\n");
        printf("2. Consultar instalacao por UC\n");
        printf("3. Atualizar titular e tipo\n");
        printf("4. Remover instalacao\n");
        printf("5. Listar todas (ordenadas por UC)\n");
        printf("6. Listar instalacoes sem energia\n");
        printf("7. Listar por tipo\n");
        printf("0. Voltar\n");
        op = ler_int("Opcao: ");

        if (op == 1) {
            int uc = ler_int("Numero da UC: ");
            char titular[100];
            ler_texto("Titular: ", titular, sizeof(titular));
            int tipo = ler_tipo_instalacao();

            Instalacao *inst = criar_instalacao(uc, titular, tipo);
            if (inst == NULL) {
                printf("Sem memoria para criar instalacao.\n");
                continue;
            }
            int inseriu = 0;
            *raiz = avl_inserir(*raiz, inst, &inseriu);
            if (inseriu) {
                printf("Instalacao UC %d cadastrada com sucesso.\n", uc);
            } else {
                free(inst);
                printf("Erro: UC %d ja esta cadastrada.\n", uc);
            }

        } else if (op == 2) {
            int uc = ler_int("UC para consultar: ");
            NoAVL *no = avl_buscar(*raiz, uc);
            if (no == NULL) {
                printf("UC %d nao encontrada.\n", uc);
            } else {
                Instalacao *inst = no->dado;
                printf("UC %d | %s | Tipo %d | %s\n",
                       inst->uc, inst->titular, inst->tipo,
                       inst->status == STATUS_SEM_ENERGIA ? "SEM energia" : "Com energia");
            }

        } else if (op == 3) {
            int uc = ler_int("UC para atualizar: ");
            char titular[100];
            ler_texto("Novo titular: ", titular, sizeof(titular));
            int tipo = ler_tipo_instalacao();

            if (avl_atualizar(*raiz, uc, titular, tipo)) {
                printf("Instalacao UC %d atualizada.\n", uc);
            } else {
                printf("UC %d nao encontrada.\n", uc);
            }

        } else if (op == 4) {
            int uc = ler_int("UC para remover: ");
            NoAVL *no = avl_buscar(*raiz, uc);
            if (no == NULL) {
                printf("UC %d nao encontrada.\n", uc);
            } else if (no->dado->status == STATUS_SEM_ENERGIA) {
                printf("Nao e possivel remover: UC %d possui chamado ativo.\n", uc);
            } else {
                int removeu = 0;
                *raiz = avl_remover(*raiz, uc, &removeu);
                if (removeu) {
                    printf("Instalacao UC %d removida.\n", uc);
                }
            }

        } else if (op == 5) {
            if (*raiz == NULL) {
                printf("Nenhuma instalacao cadastrada.\n");
            } else {
                avl_listar_todas(*raiz);
            }

        } else if (op == 6) {
            int total = avl_contar_sem_energia(*raiz);
            printf("Total sem energia: %d\n", total);
            if (total > 0) {
                avl_listar_sem_energia(*raiz);
            }

        } else if (op == 7) {
            int tipo = ler_tipo_instalacao();
            avl_listar_por_tipo(*raiz, tipo);
        }
    } while (op != 0);
}

// ---------------------------------------------------------------
// Submenu 2: Fase de Abertura (Central / Min-Heap)
// ---------------------------------------------------------------

static void menu_chamados(Central *central, NoAVL *raiz, Historico *hist) {
    int op;
    do {
        printf("\n=== FASE DE ABERTURA (CENTRAL DE CHAMADOS) ===\n");
        printf("1. Abrir novo chamado\n");
        printf("2. Consultar proximo chamado a ser despachado\n");
        printf("3. Listar fila de chamados (por prioridade)\n");
        printf("4. Cancelar chamado aberto por UC\n");
        printf("0. Voltar\n");
        op = ler_int("Opcao: ");

        if (op == 1) {
            int uc = ler_int("UC da instalacao: ");
            int tipo = ler_tipo_chamado();
            int ordem = 0;

            int res = central_abrir_chamado(central, raiz, uc, tipo, &ordem);
            if (res == ABERTURA_OK) {
                printf("Chamado #%d aberto com sucesso para UC %d.\n", ordem, uc);
            } else if (res == ABERTURA_UC_INEXISTENTE) {
                printf("Erro: UC %d nao esta cadastrada.\n", uc);
            } else if (res == ABERTURA_DUPLICADO) {
                printf("Alerta: UC %d ja possui chamado ativo!\n", uc);
            } else {
                printf("Erro: sem memoria para abrir chamado.\n");
            }

        } else if (op == 2) {
            NoChamado *topo = central_proximo(central);
            if (topo == NULL) {
                printf("Nenhum chamado aguardando na Central.\n");
            } else {
                Chamado *c = topo->dado;
                printf("Proximo: #%d | UC %d | Urgencia %d | Tipo %d\n",
                       c->ordem_chegada, c->uc_instalacao, c->urgencia, c->tipo);
            }

        } else if (op == 3) {
            central_listar(central);

        } else if (op == 4) {
            int uc = ler_int("UC do chamado a cancelar: ");
            if (central_cancelar_chamado(central, raiz, hist, uc)) {
                printf("Chamado da UC %d cancelado e enviado ao historico.\n", uc);
            } else {
                printf("Nenhum chamado aberto encontrado na Central para a UC %d.\n", uc);
            }
        }
    } while (op != 0);
}

// ---------------------------------------------------------------
// Submenu 3: Fase de Atendimento (Equipes e Despacho)
// ---------------------------------------------------------------

static void menu_atendimento(Central *central, Equipes *equipes, NoAVL *raiz, Historico *hist) {
    int op;
    do {
        printf("\n=== FASE DE ATENDIMENTO (EQUIPES E DESPACHO) ===\n");
        printf("1. Cadastrar equipe\n");
        printf("2. Despachar proximo chamado\n");
        printf("3. Encerrar atendimento de uma equipe\n");
        printf("4. Listar equipes disponiveis\n");
        printf("5. Listar equipes em atendimento\n");
        printf("6. Consultar equipe por nome\n");
        printf("7. Consultar qual equipe atende uma UC\n");
        printf("0. Voltar\n");
        op = ler_int("Opcao: ");

        if (op == 1) {
            char nome[50];
            ler_texto("Nome da equipe: ", nome, sizeof(nome));
            int tipo = ler_tipo_equipe();

            Equipe *eq = criar_equipe(nome, tipo);
            if (eq == NULL) {
                printf("Sem memoria para criar equipe.\n");
                continue;
            }
            if (equipes_cadastrar(equipes, eq)) {
                printf("Equipe \"%s\" cadastrada.\n", nome);
            } else {
                free(eq);
                printf("Erro: ja existe uma equipe chamada \"%s\".\n", nome);
            }

        } else if (op == 2) {
            NoChamado *ch = NULL;
            NoEquipe *eq = NULL;
            int res = despachar_proximo(central, equipes, &ch, &eq);

            if (res == DESPACHO_OK) {
                printf("Despachado: chamado #%d (UC %d, urgencia %d) -> equipe \"%s\".\n",
                       ch->dado->ordem_chegada, ch->dado->uc_instalacao,
                       ch->dado->urgencia, eq->dado->nome);
            } else if (res == DESPACHO_SEM_CHAMADO) {
                printf("Nao ha chamados aguardando na Central.\n");
            } else {
                printf("Nenhuma equipe disponivel do tipo exigido no momento.\n");
            }

        } else if (op == 3) {
            char nome[50];
            ler_texto("Nome da equipe que concluiu o atendimento: ", nome, sizeof(nome));
            NoChamado *enc = NULL;
            int res = encerrar_atendimento(equipes, raiz, hist, nome, &enc);

            if (res == ENCERRAMENTO_OK) {
                printf("Atendimento encerrado: chamado #%d (UC %d) concluido. Energia restaurada!\n",
                       enc->dado->ordem_chegada, enc->dado->uc_instalacao);
            } else if (res == ENCERRAMENTO_EQUIPE_INEXISTENTE) {
                printf("Erro: equipe \"%s\" nao encontrada.\n", nome);
            } else {
                printf("A equipe \"%s\" nao esta em atendimento no momento.\n", nome);
            }

        } else if (op == 4) {
            equipes_listar_disponiveis(equipes);

        } else if (op == 5) {
            equipes_listar_em_atendimento(equipes);

        } else if (op == 6) {
            char nome[50];
            ler_texto("Nome da equipe: ", nome, sizeof(nome));
            consultar_equipe_por_nome(equipes, nome);

        } else if (op == 7) {
            int uc = ler_int("UC para consultar: ");
            NoEquipe *eq = equipe_que_atende_uc(equipes, uc);
            if (eq == NULL) {
                printf("Nenhuma equipe esta em atendimento para a UC %d.\n", uc);
            } else {
                printf("A UC %d esta sendo atendida pela equipe \"%s\".\n",
                       uc, eq->dado->nome);
            }
        }
    } while (op != 0);
}

// ---------------------------------------------------------------
// Submenu 4: Historico (Lista Duplamente Encadeada)
// ---------------------------------------------------------------

static void menu_historico(Historico *hist) {
    int op;
    hist_primeira_pagina(hist);

    do {
        printf("\n=== HISTORICO DE CHAMADOS ===\n");
        hist_mostrar_pagina(hist);
        printf("\n1. Proxima pagina\n");
        printf("2. Pagina anterior\n");
        printf("3. Voltar a pagina 1\n");
        printf("4. Consulta por equipe\n");
        printf("5. Consulta por UC\n");
        printf("6. Consulta de chamados cancelados\n");
        printf("7. Consulta por tipo de chamado\n");
        printf("0. Voltar\n");
        op = ler_int("Opcao: ");

        if (op == 1) {
            if (!hist_proxima_pagina(hist)) {
                printf("Voce ja esta na ultima pagina.\n");
            }
        } else if (op == 2) {
            if (!hist_pagina_anterior(hist)) {
                printf("Voce ja esta na primeira pagina.\n");
            }
        } else if (op == 3) {
            hist_primeira_pagina(hist);
        } else if (op == 4) {
            char nome[50];
            ler_texto("Nome da equipe: ", nome, sizeof(nome));
            hist_consulta_por_equipe(hist, nome);
        } else if (op == 5) {
            int uc = ler_int("UC da instalacao: ");
            hist_consulta_por_uc(hist, uc);
        } else if (op == 6) {
            hist_consulta_cancelados(hist);
        } else if (op == 7) {
            int tipo = ler_tipo_chamado();
            hist_consulta_por_tipo(hist, tipo);
        }
    } while (op != 0);
}

// ---------------------------------------------------------------
// Opcao extra: importar arquivos gerados pelo ./gerador
// ---------------------------------------------------------------

static void carregar_dados_teste(NoAVL **raiz, Central *central, Equipes *equipes) {
    char linha[256];
    int n_inst = 0, n_eq = 0, n_ch = 0;

    FILE *f = fopen("instalacoes.txt", "r");
    if (f == NULL) {
        printf("Arquivos de teste nao encontrados. Execute ./gerador primeiro.\n");
        return;
    }
    while (fgets(linha, sizeof(linha), f) != NULL) {
        int uc, tipo;
        char titular[100];
        if (sscanf(linha, "%d;%d;%99[^\r\n]", &uc, &tipo, titular) == 3) {
            Instalacao *inst = criar_instalacao(uc, titular, tipo);
            if (inst != NULL) {
                int ok = 0;
                *raiz = avl_inserir(*raiz, inst, &ok);
                if (ok) {
                    n_inst++;
                } else {
                    free(inst);
                }
            }
        }
    }
    fclose(f);

    f = fopen("equipes.txt", "r");
    if (f != NULL) {
        while (fgets(linha, sizeof(linha), f) != NULL) {
            int tipo;
            char nome[50];
            if (sscanf(linha, "%d;%49[^\r\n]", &tipo, nome) == 2) {
                Equipe *eq = criar_equipe(nome, tipo);
                if (eq != NULL) {
                    if (equipes_cadastrar(equipes, eq)) {
                        n_eq++;
                    } else {
                        free(eq);
                    }
                }
            }
        }
        fclose(f);
    }

    f = fopen("chamados.txt", "r");
    if (f != NULL) {
        while (fgets(linha, sizeof(linha), f) != NULL) {
            int uc, tipo;
            int ordem = 0;
            if (sscanf(linha, "%d;%d", &uc, &tipo) == 2) {
                if (central_abrir_chamado(central, *raiz, uc, tipo, &ordem) == ABERTURA_OK) {
                    n_ch++;
                }
            }
        }
        fclose(f);
    }

    printf("Carga concluida: %d instalacoes, %d equipes e %d chamados carregados.\n",
           n_inst, n_eq, n_ch);
}

// ---------------------------------------------------------------
// Programa principal
// ---------------------------------------------------------------

int main(void) {
    NoAVL *raiz = NULL;
    Central c;
    Equipes equipes;
    Historico historico;

    central_iniciar(&c);
    equipes_iniciar(&equipes);
    hist_iniciar(&historico);

    int op;
    do {
        printf("\n===========================================\n");
        printf(" OPERACAO TEMPORAL - CENTRAL DE DESPACHO\n");
        printf("===========================================\n");
        printf("1. Instalacoes (AVL)\n");
        printf("2. Fase de Abertura (Chamados / Central)\n");
        printf("3. Fase de Atendimento (Equipes / Despacho)\n");
        printf("4. Historico de Chamados\n");
        printf("5. Carregar dados de teste (./gerador)\n");
        printf("0. Sair\n");
        op = ler_int("Opcao: ");

        if (op == 1) {
            menu_instalacoes(&raiz);
        } else if (op == 2) {
            menu_chamados(&c, raiz, &historico);
        } else if (op == 3) {
            menu_atendimento(&c, &equipes, raiz, &historico);
        } else if (op == 4) {
            menu_historico(&historico);
        } else if (op == 5) {
            carregar_dados_teste(&raiz, &c, &equipes);
        }
    } while (op != 0);

    // Libera toda a memoria de cada modulo antes de encerrar (Valgrind limpo)
    central_liberar(&c);
    equipes_liberar(&equipes);
    hist_liberar(&historico);
    avl_liberar(raiz);

    printf("Sistema encerrado.\n");
    return 0;
}