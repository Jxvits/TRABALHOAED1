CC      = gcc
CFLAGS  = -Wall -Wextra -g
SRC_DIR = src
OBJ_DIR = obj

OBJS = $(OBJ_DIR)/avl_instalacoes.o $(OBJ_DIR)/central.o $(OBJ_DIR)/despacho.o $(OBJ_DIR)/heap.o $(OBJ_DIR)/equipes.o $(OBJ_DIR)/historico.o
HEADERS = $(wildcard $(SRC_DIR)/*.h)

all: central gerador

central: $(OBJS) $(OBJ_DIR)/main.o
	$(CC) $(CFLAGS) -o $@ $^

gerador: $(OBJ_DIR)/gerador.o
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

valgrind: central
	valgrind --leak-check=full --show-leak-kinds=all ./central

clean:
	rm -rf $(OBJ_DIR) central gerador

.PHONY: all clean valgrind
