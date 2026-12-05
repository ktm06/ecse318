# ecse 318 lab 5
# Group 9
# Luke Stephenson <les207@case.edu>
# Kippei Miki <ktm63@case.edu>
# Adewola Orogade <axo316@case.edu>

# builds the lab 5 program the same way as the starter's readme:
#   bison -d parse.y ; flex tokens.l ; gcc main.c lex.yy.c parse.tab.c (plus circuit.c)

lab5: main.c circuit.c circuit.h parse.tab.c lex.yy.c
	gcc -o lab5 main.c circuit.c parse.tab.c lex.yy.c

parse.tab.c parse.tab.h: parse.y
	bison -d parse.y

lex.yy.c: tokens.l parse.tab.h
	flex tokens.l

run: lab5
	./lab5 s27.v

clean:
	rm -f lab5 parse.tab.c parse.tab.h lex.yy.c

.PHONY: run clean
