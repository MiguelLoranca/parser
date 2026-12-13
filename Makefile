CC      = cc
CFLAGS  = -std=c11 -Wall -Wextra
LEXER   = lexer

build: app.c $(LEXER)/build/liblexer.a
	$(CC) $(CFLAGS) -I$(LEXER)/include app.c $(LEXER)/build/liblexer.a -o $@

$(LEXER)/build/liblexer.a:
	$(MAKE) -C $(LEXER)

clean:
	rm -f build

.PHONY: clean
