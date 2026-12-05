// main.c - ecse 318 lab 5
// Group 9
// Luke Stephenson <les207@case.edu>
// Kippei Miki <ktm63@case.edu>
// Adewola Orogade <axo316@case.edu>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "circuit.h"

extern	int	yyparse();
extern	FILE	*yyin;
extern	int	parse_errors;

// reads one circuit file, then runs parts a through d of the lab on it
void
parse_file(char *vhdl_file)
{
  yyin = fopen(vhdl_file, "r");
  if (yyin == 0)
    {
      fprintf(stderr, "Could not open vhdl input file (%s)\n", vhdl_file);
      exit(1);
    }

  // the parser calls the functions in circuit.c to save every input, output and gate
  yyparse();
  fclose(yyin);
  if (parse_errors > 0)
    exit(1);

  // part a: connect the saved gates through their fanin and fanout lists
  if (connect_gates() != 0)
    exit(1);

  // part b: put a buf gate on each branch of every gate with more than one fanout
  add_fanout_buffers();

  // part c: give every gate a level
  if (levelize() < 0)
    exit(1);

  // part d: print the number of gates per level, then the intermediate file listing
  print_level_counts();
  printf("\n");
  print_circuit();

  free_circuit();
}

char *program_path;

/*
 * Return true if the given name corresponds to an executable file
 * in the given directory.
 */
int is_executable (char *dir, char *name)
{
  struct stat buffer;
  char p[2048];

  strcpy (p, dir);
  strcat (p, "/");
  strcat (p, name);
  if (stat (p, &buffer) == -1)
    return 0;
  if (buffer.st_mode & 1)
    return 1;
  return 0;
}


/*
 *	Given the program name (as provided on the command line)
 *	return a path to the corresponding file from which the program
 *	was executed.
 */
char *get_program_path (char *name)
{
  char *result, *path;

  /* if name has '/' in it, it is good enough for a path */
  if (index (name, '/'))
    {
      result = (char *) malloc (strlen (name) + 1);
      strcpy (result, name);
      return result;
    }

  /* search for name in the directories of the search path */

  /* get the PATH environment variable */
  path = (char *) getenv ("PATH");
  if (!path){
    printf ("getenv failed to get value of PATH");
    exit(0);
  }

  while (*path) {
      char *scan;

      scan = path;
      while (*scan && (*scan != ':')) scan++;
      if (scan == path) {
	     path++;
	     continue;
	  }
      *scan = '\0';
      if (is_executable (path, name)) {
	     result = (char *) malloc (strlen (path) + strlen (name) + 2);
	     strcpy (result, path);
	     strcat (result, "/");
	     strcat (result, name);
	     *scan = ':';
	     return result;
	  }
      *scan = ':';
      path = scan + 1;
  }
  printf ("could not locate executable file for '%s'", name);
  exit(0);
}


int main (int argc, char **argv)
{
  char *op, *argv0;
  int files;

  argv0 = argv[0];
  program_path = get_program_path (argv0);

  argv++;
  files = 0;
  while (*argv) {
      op = *argv++;
      if (*op != '-') {
	     parse_file (op);
	     files++;
	     continue;
	  }
      op++;
   }

  // no circuit file was given on the command line
  if (files == 0) {
      fprintf(stderr, "usage: %s circuit.v\n", argv0);
      return 1;
  }
  return 0;
}
