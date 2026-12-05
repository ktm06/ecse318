%{
// parse.y - ecse 318 lab 5
// Group 9
// Luke Stephenson <les207@case.edu>
// Kippei Miki <ktm63@case.edu>
// Adewola Orogade <axo316@case.edu>

#include 	<stdio.h>
#include 	<stdlib.h>
#include 	"circuit.h"

extern int yyerror(const char *s);
extern int yyparse();
extern int yylex();
extern int    yylineno ;
int    parse_errors = 0;   // counts syntax errors so main can stop on a bad file

#define YYDEBUG 1
%}

%start  module

%union {
        char *id;
	unsigned long	ln;
}


/* Keywords */

%token NAND WIRE AND OR NOR XOR XNOR BUF NOT DFF OUTPUT INPUT MoDULE ENDMoDULE

/* string or number or name */
%token <id> _NAME _STRING
%token <ln> _NUMBER
%token <ln> _BASENUMBER

// gate_type hands its gate type code up to gate_instantiation
%type  <ln> gate_type

/* Directives */

%%

module:
      	MoDULE _NAME  '(' port_list ')' ';'
		{
		  // the module's port names are declared again on the input/output lines, so drop them here
		  free($2);
		  forget_names();
		}
	  module_items ENDMoDULE
	;

port_list: port_ref
	| port_list ',' port_ref
	;

// each name inside ( ... ) is saved in order, so the first saved name is a gate's output
port_ref: _NAME				{ save_name($1); }
	;

module_items: module_item
	| module_items module_item
	;

module_item: input_declaration
	| output_declaration		/* Done */
	| net_declaration		/* Done */
	| gate_instantiation		/* Done */
        | error ';'			{ forget_names(); }
	;

input_declaration: INPUT  NAME_list ';'		{ make_inputs(); }
	;

output_declaration: OUTPUT  NAME_list ';'	{ make_outputs(); }
	;

NAME_list: _NAME			{ save_name($1); }
	| NAME_list ',' _NAME		{ save_name($3); }
	;

// wires are just connections, the gates that drive and read them hold all the information
net_declaration:
          net_type NAME_list ';'	{ forget_names(); }
	;

net_type: WIRE
	;

// e.g. "nor xg12 (g10, g11, g14);" gives type nor, name xg12, and saved names g10 g11 g14
gate_instantiation:
	  gate_type   _NAME '(' port_list ')' ';'	{ make_gate((GateType)$1, $2); }
	;

gate_type: AND 					{ $$ = G_AND;  }
	| NAND 					{ $$ = G_NAND; }
	| OR 					{ $$ = G_OR;   }
	| NOR 					{ $$ = G_NOR;  }
	| XOR 					{ $$ = G_XOR;  }
	| XNOR					{ $$ = G_XNOR; }
	| BUF 					{ $$ = G_BUF;  }
	| NOT 					{ $$ = G_NOT;  }
	| DFF					{ $$ = G_DFF;  }
	;


%%

extern char *yytext;

int yyerror(const char*s){

        parse_errors++;
        fprintf(stderr, "line %d: '%s'  near '%s' \n",yylineno,s, yytext);
        return 0;
}
