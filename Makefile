CXX      := g++
CC       := gcc
CXXFLAGS := -Wall -Wextra -std=c++17 -O3
CFLAGS   := -Wall -Wextra
INCLUDES := -I. -Ilexer -Iparser -Iinterpreter -Itypechecker -Ibuild

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/main

CPP_SRCS := $(wildcard *.cpp) \
            $(wildcard parser/*.cpp) \
            $(wildcard interpreter/*.cpp) \
            $(wildcard typechecker/*.cpp) \
            lexer/lexer.cpp

BISON_SRC := parser/yaccfile.grm
FLEX_SRC  := lexer/lexfile.lex
BISON_C   := $(BUILD_DIR)/parser.tab.c
BISON_H   := $(BUILD_DIR)/parser.tab.h
FLEX_C    := $(BUILD_DIR)/lex.yy.c

CPP_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(CPP_SRCS))
GEN_OBJS := $(BUILD_DIR)/parser.tab.o $(BUILD_DIR)/lex.yy.o

OBJS := $(CPP_OBJS) $(GEN_OBJS)

.PHONY: all clean test

all: $(TARGET) 

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: %.cpp $(BISON_H)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/parser.tab.o: $(BISON_C)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD_DIR)/lex.yy.o: $(FLEX_C)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BISON_C) $(BISON_H): $(BISON_SRC)
	@mkdir -p $(dir $@)
	bison -Wall -Wconflicts-sr -Wconflicts-rr -Wcounterexamples -d -t -o $(BISON_C) $(BISON_SRC)

$(FLEX_C): $(FLEX_SRC) $(BISON_H)
	@mkdir -p $(dir $@)
	flex -o $@ $(FLEX_SRC)

test:
	python ./testfiles/run_tests.py

clean:
	rm -rf $(BUILD_DIR)
