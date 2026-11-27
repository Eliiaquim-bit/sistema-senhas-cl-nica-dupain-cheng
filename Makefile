CC     = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic

senhas: src/senhas.c
	$(CC) $(CFLAGS) -o senhas src/senhas.c

# Roda cada exemplo e compara com a saida esperada (exemplos/saida*.txt)
test: senhas
	@for e in exemplos/entrada*.txt; do \
	  s=$$(echo $$e | sed 's/entrada/saida/'); \
	  if ./senhas < $$e | diff -q - $$s > /dev/null; then echo "OK    $$e"; \
	  else echo "FALHA $$e"; exit 1; fi; \
	done

# Compila com informacoes de depuracao para usar no gdb
debug: src/senhas.c
	$(CC) $(CFLAGS) -g -O0 -o senhas_debug src/senhas.c

clean:
	rm -f senhas senhas_debug
