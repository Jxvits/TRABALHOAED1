# Operação Temporal — Central de Despacho da Rede Elétrica

Trabalho Final de Algoritmos e Estruturas de Dados I — UFPel.

> **Status:** concluído.

## Compilação e execução

No Linux:

```bash
make            # compila central e gerador (gcc -Wall -Wextra -g)
./central       # executa a Central de Despacho (inicia vazia, entrada manual)
./gerador       # gera arquivos de dados fictícios interativamente
make valgrind   # checa vazamentos de memória
make clean      # remove binários e objetos
```

No Windows (MinGW):

```powershell
mingw32-make
.\central.exe
.\gerador.exe
```

### Carga opcional de dados de teste

O sistema `./central` inicia vazio para entrada manual pelo menu. Para testes de volume (demonstração da AVL e paginação do histórico), execute `./gerador` (modo interativo ou passando quantidades via argumento, ex.: `./gerador 1000 10 200`) para criar `instalacoes.txt`, `equipes.txt` e `chamados.txt` e selecione a **opção 5** no menu principal para importá-los.

## Estrutura do projeto

```text
src/
  modelo.h              entidades (Instalacao, Chamado, Equipe) e nós reaproveitáveis
  avl_instalacoes.h/.c  Módulo 1 — Árvore AVL
  heap.h/.c             Módulo 2 — Min-Heap (fila de prioridade)
  central.h/.c          Integração AVL + Heap + Histórico (abertura e cancelamento)
  equipes.h/.c          Módulo 3 — Filas FIFO + Lista Simplesmente Encadeada
  despacho.h/.c         Integração Central + Equipes + AVL + Histórico (despacho e encerramento)
  historico.h/.c        Módulo 4 — Lista Duplamente Encadeada (paginação e consultas)
  main.c                menu interativo e importação opcional de testes
  gerador.c             gerador de dados fictícios
docs/                   enunciado, anotações e referências
```

## Estruturas de dados escolhidas

| Módulo | Estrutura | Justificativa |
|---|---|---|
| 1 — Instalações | Árvore AVL (altura guardada no nó) | Milhões de UCs, muita busca e pouca escrita: busca em O(log n) com balanceamento em O(1) por nó |
| 2 — Chamados | Min-Heap em vetor dinâmico de ponteiros | Mais urgente no topo em O(1); inserção/remoção em O(log n); desempate por ordem de chegada |
| 3 — Equipes | 2 Filas (Linha viva / Rede) + Lista Simples | Fila garante que a equipe disponível há mais tempo sai primeiro (O(1)); lista simples para as em atendimento, que podem terminar fora de ordem |
| 4 — Histórico | Lista Duplamente Encadeada | Inserção em O(1) e navegação em páginas de 5 avançando e voltando em O(5) |

## Decisões de projeto

1. **Bloqueio de duplicatas em O(log n):** verificado diretamente via `status == STATUS_SEM_ENERGIA` no nó da AVL, sem varrer o heap ou as equipes.
2. **Cálculo de urgência:** `Fio caído` = urgência 1; instalação de `Serviço essencial` = urgência 2; demais casos = urgência 3.
3. **Ordem de chegada (senha):** o contador `ultima_ordem` só é incrementado se o chamado for efetivamente inserido no heap.
4. **Compatibilidade de equipes:** `Fio caído` exige equipe de `Linha viva`; os demais tipos de chamado exigem equipe de `Rede`.
5. **Falta de equipe disponível:** o chamado bloqueado é pulado (mantendo urgência e ordem de chegada intactas na Central) e o próximo chamado atendível é despachado.
6. **Cancelamento de chamados:** permitido apenas enquanto o chamado ainda aguarda na Central (aberto), sendo então movido ao Histórico.
7. **Ordenação e paginação do histórico:** os chamados mais recentes são inseridos no início da lista; a cada nova inserção, a exibição volta para a página 1.
8. **Remoção segura de instalações:** o menu valida `STATUS_COM_ENERGIA` antes de chamar `avl_remover()`, impedindo a exclusão de UCs com chamado ativo.
9. **Posse de memória em UC duplicada:** quando a inserção na AVL falha por duplicata, a árvore não assume posse do ponteiro e o chamador executa `free()`.
10. **Separação entre lógica e interface:** os módulos de dados retornam códigos numéricos de resultado; apenas a interface (`main.c`) exibe mensagens ao usuário.