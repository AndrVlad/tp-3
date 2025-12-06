C_SOURCES = lex.yy.c yacc.tab.c util.c lexer.c
CPP_SOURCES = compiler.cpp
OUTPUT = tp-3.exe

# Определение компиляторов (можно переопределить через переменные окружения)
CC = gcc
CXX = g++

flex: lex.l
	flex lex.l

bison: yacc.y
	bison -d yacc.y

all: flex bison
	$(CC) -c $(C_SOURCES)
	$(CXX) -c $(CPP_SOURCES)
	$(CXX) *.o -o $(OUTPUT)
	rm -f *.o

clean:
	rm -f $(OUTPUT) lex.yy.c yacc.tab.c yacc.tab.h yacc.output *.o

rebuild: clean all

test: all
	./$(OUTPUT)