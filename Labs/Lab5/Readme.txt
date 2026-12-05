ECSE 318 Lab 5
Group 9
Luke Stephenson <les207@case.edu>
Kippei Miki <ktm63@case.edu>
Adewola Orogade <axo316@case.edu>

To compile:
	bison -d parse.y
	flex tokens.l
	gcc main.c circuit.c lex.yy.c parse.tab.c -o lab5

	(or just: make)

To Run:

	./lab5 s27.v

The output from running on s27.v is in s27_output.txt.


Design notes (choices the handout leaves open):

1. GateType codes: 0 input, 1 buf, 2 not, 3 and, 4 nand, 5 or, 6 nor,
   7 xor, 8 xnor, 9 dff.
2. Primary inputs are stored as gates (type 0, no fanin) so that every fanin
   entry points to a gate. The header for s27 is "26 4 1 3":
   4 inputs + 13 gates + 9 added BUFs = 26 gates.
3. One BUF is added per fanout branch, so every line is its own gate. Each BUF
   is named <stem net>_<gate it feeds>, e.g. G8_XG7, and is listed right after
   its stem.
4. A DFF's level is 0 (its Q is a pseudo input). Its fanin is the gate driving D.
5. Gates are numbered 1, 2, 3, ... in the order listed. The fanin and fanout
   lists use these numbers.
6. The netlist can use dff or dff1. The extra "end" line in the handout's
   netlist is skipped.
