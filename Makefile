CC       = cc
CFLAGS   = -std=c11 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
CPPFLAGS = -I$(LEXER)/include -MMD -MP
LDFLAGS  = -fsanitize=address,undefined

LEXER    = lexer
BUILD    = build
OBJDIR   = $(BUILD)/obj
TARGET   = $(BUILD)/parser
LEXERLIB = $(LEXER)/build/liblexer.a

SRCS = app.c ast/ast.c parser/parser.c utils/arena.c ast/ast_print.c
OBJS = $(SRCS:%.c=$(OBJDIR)/%.o)
DEPS = $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS) $(LEXERLIB)
	$(CC) $(LDFLAGS) $(OBJS) $(LEXERLIB) -o $@

$(OBJDIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(LEXERLIB): FORCE
	$(MAKE) -C $(LEXER)

FORCE:

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD)

-include $(DEPS)

.PHONY: all run clean FORCE
