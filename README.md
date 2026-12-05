# Operação Temporal — Central de Despacho da Rede Elétrica

Trabalho Final de Algoritmos e Estruturas de Dados I — UFPel.

> **Status:** em desenvolvimento. Veja `docs/ANOTACOES_Passos_3_e_4.txt` para o andamento.

## Compilação e execução

```bash
make            # compila central e gerador (gcc -Wall -Wextra -g)
./central       # executa a Central de Despacho
./gerador       # gera dados fictícios
make valgrind   # checa vazamentos de memória
make clean      # remove binários e objetos
```

## Estrutura do projeto

```
src/
  modelo.h              entidades (Instalacao, Chamado, Equipe) e nós reaproveitáveis
  avl_instalacoes.h/.c  Módulo 1 — Árvore AVL
  heap.h/.c             Módulo 2 — Min-Heap (fila de prioridade)
  equipes.h/.c          Módulo 3 — Filas + Lista Simplesmente Encadeada
  historico.h/.c        Módulo 4 — Lista Duplamente Encadeada
  main.c                menu / interface
  gerador.c             gerador de dados fictícios
docs/                   enunciado, anotações e referências
```

## Estruturas de dados escolhidas

| Módulo | Estrutura | Justificativa |
|---|---|---|
| 1 — Instalações | Árvore AVL (altura guardada no nó) | Milhões de UCs, muita busca e pouca escrita: busca em O(log n) com balanceamento em O(1) por nó |
| 2 — Chamados | Min-Heap em vetor dinâmico de ponteiros | Mais urgente no topo em O(1); inserção/remoção em O(log n); desempate por ordem de chegada |
| 3 — Equipes | 2 Filas (Linha viva / Rede) + Lista Simples | Fila garante que a equipe disponível há mais tempo sai primeiro (O(1)); lista simples para as em atendimento, que podem terminar fora de ordem |
| 4 — Histórico | Lista Duplamente Encadeada | Inserção em O(1) e navegação em páginas de 5 avançando e voltando |

## Dúvidas levadas ao professor

_(preencher)_

## Decisões onde o enunciado é omisso

_(preencher — ver lista em `docs/ANOTACOES_Passos_3_e_4.txt`)_
