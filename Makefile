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

# tests link every object except app.o, which has its own main()
TEST_SRCS = $(wildcard tests/*.c)
TEST_OBJS = $(TEST_SRCS:%.c=$(OBJDIR)/%.o) $(filter-out $(OBJDIR)/app.o,$(OBJS))
TEST_BIN  = $(BUILD)/tests/test_parser

DEPS = $(OBJS:.o=.d) $(TEST_SRCS:%.c=$(OBJDIR)/%.d)

all: $(TARGET)

$(TARGET): $(OBJS) $(LEXERLIB)
	$(CC) $(LDFLAGS) $(OBJS) $(LEXERLIB) -o $@

$(TEST_BIN): $(TEST_OBJS) $(LEXERLIB)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $(TEST_OBJS) $(LEXERLIB) -o $@

$(OBJDIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(LEXERLIB): FORCE
	$(MAKE) -C $(LEXER)

FORCE:

run: $(TARGET)
	./$(TARGET)

# make clean && make DEBUG=1 tests
tests: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD)
	$(MAKE) -C $(LEXER) clean

-include $(DEPS)

.PHONY: all run tests clean FORCE