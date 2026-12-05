// circuit.h - ecse 318 lab 5
// Group 9
// Luke Stephenson <les207@case.edu>
// Kippei Miki <ktm63@case.edu>
// Adewola Orogade <axo316@case.edu>

// declares the gate record (figure p2) and the functions that build,
// buffer, levelize and print the circuit.

#ifndef CIRCUIT_H
#define CIRCUIT_H

// integer codes printed in the gatetype column of the intermediate file
typedef enum {
    G_INPUT = 0,  // primary input, stored as a gate with no fanin
    G_BUF   = 1,
    G_NOT   = 2,
    G_AND   = 3,
    G_NAND  = 4,
    G_OR    = 5,
    G_NOR   = 6,
    G_XOR   = 7,
    G_XNOR  = 8,
    G_DFF   = 9
} GateType;

// one record per gate, following figure p2 of the handout
typedef struct Gate {
    char         *name;      // gate name from the circuit file (xg1, xg2, ...); a primary input uses its net name
    GateType      type;      // gate type code from the enum above
    struct Gate **fanin;     // list of pointers to the gates that drive this gate's inputs
    int           nfanin;    // number of entries in fanin
    struct Gate **fanout;    // list of pointers to the gates this gate's output drives
    int           nfanout;   // number of entries in fanout
    struct Gate  *next;      // pointer to the next gate in the circuit

    char  *net;              // name of the net (wire) this gate drives, e.g. g10
    char **in_nets;          // names of the nets on this gate's inputs, turned into fanin pointers later
    int    nin_nets;         // number of entries in in_nets
    int    is_output;        // 1 if this gate drives a primary output, 0 otherwise
    int    level;            // distance from the primary inputs / dffs, -1 means not assigned yet
    int    id;               // the number used for this gate in the fanin/fanout lists of the listing
} Gate;

// called by the parser (parse.y) while it reads the circuit file
void save_name(char *name);
void forget_names(void);
void make_inputs(void);
void make_outputs(void);
void make_gate(GateType type, char *gate_name);

// called by main.c after parsing, one per part of the lab
int  connect_gates(void);         // part a
int  add_fanout_buffers(void);    // part b
int  levelize(void);              // part c
void print_level_counts(void);    // part d.1
void print_circuit(void);         // part d.2
void free_circuit(void);

#endif
