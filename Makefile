CC      = cc
CFLAGS  = -std=c11 -Wall -Wextra
LEXER   = lexer
BUILD   = build
TARGET  = $(BUILD)/parser

$(TARGET): app.c $(LEXER)/build/liblexer.a | $(BUILD)
	$(CC) $(CFLAGS) -I$(LEXER)/include app.c $(LEXER)/build/liblexer.a -o $@

$(LEXER)/build/liblexer.a:
	$(MAKE) -C $(LEXER)

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -f $(TARGET)

.PHONY: clean
