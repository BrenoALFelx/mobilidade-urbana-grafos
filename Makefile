CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2

mobilidade: mobilidade.c
	$(CC) $(CFLAGS) $< -o $@

teste: mobilidade
	python3 testes/testar.py ./mobilidade

limpar:
	rm -f mobilidade mobilidade.exe

.PHONY: teste limpar
