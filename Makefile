CC       = cc
WARN     = -Wall -Wextra -Wpedantic
CFLAGS   = -std=c11 $(WARN) -O2
CPPFLAGS = -Iinclude -Isrc -I$(LEXER)/include -MMD -MP
LDFLAGS  =

# make clean && make DEBUG=1 run
# DEBUG=1 builds with AddressSanitizer, UBSan and debug info
ifeq ($(DEBUG),1)
    CFLAGS  = -std=c11 $(WARN) -g -fsanitize=address,undefined -fno-omit-frame-pointer
    LDFLAGS = -fsanitize=address,undefined
endif

LEXER    = lexer
BUILD    = build
OBJDIR   = $(BUILD)/obj
TARGET   = $(BUILD)/parser
LEXERLIB = $(LEXER)/build/liblexer.a

SRCS = app.c $(wildcard src/*/*.c)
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
	$(MAKE) -C $(LEXER) clean

-include $(DEPS)

.PHONY: all run clean FORCE
