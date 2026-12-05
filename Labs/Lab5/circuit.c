// circuit.c - ecse 318 lab 5
// Group 9
// Luke Stephenson <les207@case.edu>
// Kippei Miki <ktm63@case.edu>
// Adewola Orogade <axo316@case.edu>

// stores the gates read by the parser, connects them into a graph,
// adds a buf gate on every fanout branch, levelizes, and prints the result.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "circuit.h"

// the circuit is a linked list of gates (first and last kept so we can append)
static Gate *first_gate = NULL;
static Gate *last_gate = NULL;

// the four numbers printed on the first line of the intermediate file
static int num_gates = 0, num_inputs = 0, num_outputs = 0, num_dffs = 0;

// names collected by the parser for the line it is reading right now
static char **names = NULL;
static int num_names = 0;

// primary output names, kept until every gate exists so we can find their drivers
static char **output_names = NULL;
static int num_output_names = 0;

// adds one pointer to the end of a growable list of gate pointers
static void add_to_list(Gate ***list, int *count, Gate *g)
{
    *list = realloc(*list, (*count + 1) * sizeof(Gate *));
    (*list)[*count] = g;
    (*count)++;
}

// makes a new gate with no connections and an unassigned level
static Gate *new_gate(GateType type, char *name, char *net)
{
    Gate *g = calloc(1, sizeof(Gate));
    g->type = type;
    g->name = name;
    g->net = net;
    g->level = -1;
    return g;
}

// appends a gate to the end of the circuit's gate list
static void append_gate(Gate *g)
{
    if (last_gate == NULL)
        first_gate = g;
    else
        last_gate->next = g;
    last_gate = g;
    num_gates++;
}

// remembers one name the parser just read (the parser already copied it with strdup)
void save_name(char *name)
{
    names = realloc(names, (num_names + 1) * sizeof(char *));
    names[num_names] = name;
    num_names++;
}

// throws away the saved names, used for wire declarations and the module header
void forget_names(void)
{
    for (int i = 0; i < num_names; i++)
        free(names[i]);
    num_names = 0;
}

// turns every saved name from an "input" line into a primary input gate
void make_inputs(void)
{
    for (int i = 0; i < num_names; i++) {
        append_gate(new_gate(G_INPUT, names[i], strdup(names[i])));
        num_inputs++;
    }
    num_names = 0;  // the gates now own the name strings
}

// keeps the saved names from an "output" line until the gates are connected
void make_outputs(void)
{
    for (int i = 0; i < num_names; i++) {
        output_names = realloc(output_names, (num_output_names + 1) * sizeof(char *));
        output_names[num_output_names] = names[i];
        num_output_names++;
    }
    num_names = 0;
}

// turns a gate line like "nor xg12 (g10, g11, g14)" into a gate record.
// the first saved name is the net the gate drives, the rest are its input nets.
void make_gate(GateType type, char *gate_name)
{
    Gate *g = new_gate(type, gate_name, names[0]);
    g->nin_nets = num_names - 1;
    g->in_nets = malloc(g->nin_nets * sizeof(char *));
    for (int i = 1; i < num_names; i++)
        g->in_nets[i - 1] = names[i];
    num_names = 0;

    append_gate(g);
    if (type == G_DFF)
        num_dffs++;
}

// hash table that maps a net name to the gate that drives it
#define TABLE_SIZE 4096
typedef struct Entry {
    Gate *gate;
    struct Entry *next;
} Entry;
static Entry *table[TABLE_SIZE];

// turns a net name into a table slot number
static unsigned hash(const char *s)
{
    unsigned h = 0;
    while (*s)
        h = h * 31 + (unsigned char)*s++;
    return h % TABLE_SIZE;
}

// finds the gate that drives a net, or null if no gate drives it
static Gate *find_driver(const char *net)
{
    for (Entry *e = table[hash(net)]; e != NULL; e = e->next)
        if (strcmp(e->gate->net, net) == 0)
            return e->gate;
    return NULL;
}

// part a: fills in every gate's fanin and fanout pointer lists.
// this takes two passes because a net can be used before the gate that drives it
// is read (xg1 reads g10, but xg12, which drives g10, comes eleven lines later).
// returns 0 if the circuit is valid, -1 if a net has no driver or two drivers.
int connect_gates(void)
{
    int errors = 0;

    // pass 1: record which gate drives each net
    for (Gate *g = first_gate; g != NULL; g = g->next) {
        if (find_driver(g->net) != NULL) {
            fprintf(stderr, "error: net %s is driven by more than one gate\n", g->net);
            errors++;
            continue;
        }
        Entry *e = malloc(sizeof(Entry));
        e->gate = g;
        e->next = table[hash(g->net)];
        table[hash(g->net)] = e;
    }

    // pass 2: for each input net of each gate, link its driver to this gate in both directions
    for (Gate *g = first_gate; g != NULL; g = g->next) {
        for (int i = 0; i < g->nin_nets; i++) {
            Gate *driver = find_driver(g->in_nets[i]);
            if (driver == NULL) {
                fprintf(stderr, "error: net %s (input of %s) is not driven by anything\n",
                        g->in_nets[i], g->name);
                errors++;
                continue;
            }
            add_to_list(&g->fanin, &g->nfanin, driver);
            add_to_list(&driver->fanout, &driver->nfanout, g);
        }
    }

    // mark the gates that drive the primary outputs
    for (int i = 0; i < num_output_names; i++) {
        Gate *driver = find_driver(output_names[i]);
        if (driver == NULL) {
            fprintf(stderr, "error: output %s is not driven by anything\n", output_names[i]);
            errors++;
        } else if (!driver->is_output) {
            driver->is_output = 1;
            num_outputs++;
        }
    }

    return errors ? -1 : 0;
}

// part b: for every gate whose output goes to more than one place (a fanout stem),
// puts a buf gate on each branch so every line in the circuit has its own gate.
// a primary output counts as one of the places.
// each buf is named <stem net>_<gate it feeds>, e.g. g8_xg7, and is placed in the
// gate list right after its stem. returns the number of buf gates added.
int add_fanout_buffers(void)
{
    int added = 0;

    for (Gate *stem = first_gate; stem != NULL; stem = stem->next) {
        if (stem->nfanout == 0 || stem->nfanout + stem->is_output < 2)
            continue;

        Gate *insert_after = stem;
        for (int i = 0; i < stem->nfanout; i++) {
            Gate *dest = stem->fanout[i];

            // build the buf's name, adding _1, _2, ... if dest reads the stem on several pins.
            // the earlier branches were already replaced by bufs, so look at what each of those bufs feeds.
            int repeats = 0;
            for (int j = 0; j < i; j++)
                if (stem->fanout[j]->fanout[0] == dest)
                    repeats++;
            char name[256];
            if (repeats == 0)
                snprintf(name, sizeof(name), "%s_%s", stem->net, dest->name);
            else
                snprintf(name, sizeof(name), "%s_%s_%d", stem->net, dest->name, repeats);

            // the buf reads the stem and drives dest
            Gate *buf = new_gate(G_BUF, strdup(name), strdup(name));
            add_to_list(&buf->fanin, &buf->nfanin, stem);
            add_to_list(&buf->fanout, &buf->nfanout, dest);

            // dest now reads the buf instead of the stem (only on one pin, the one for this branch)
            for (int k = 0; k < dest->nfanin; k++) {
                if (dest->fanin[k] == stem) {
                    dest->fanin[k] = buf;
                    break;
                }
            }

            // the stem now drives the buf instead of dest
            stem->fanout[i] = buf;

            // link the buf into the gate list after the stem (and after any earlier bufs)
            buf->next = insert_after->next;
            insert_after->next = buf;
            if (last_gate == insert_after)
                last_gate = buf;
            insert_after = buf;
            num_gates++;
            added++;
        }

        // skip over the bufs we just added so the loop goes on to the next original gate
        stem = insert_after;
    }
    return added;
}

// part c: gives every gate a level.
// primary inputs and dffs start at level 0 (a dff's output acts as an input, which
// breaks the feedback loops), every other gate starts at -1. then we keep sweeping
// the gate list: a gate whose inputs all have a level gets the largest of them plus 1.
// we stop when a sweep assigns nothing new.
// returns the highest level, or -1 if some gate could never be given a level
// (that only happens if the circuit has a loop with no dff in it).
int levelize(void)
{
    int highest = 0;
    int changed;

    for (Gate *g = first_gate; g != NULL; g = g->next)
        g->level = (g->type == G_INPUT || g->type == G_DFF) ? 0 : -1;

    do {
        changed = 0;
        for (Gate *g = first_gate; g != NULL; g = g->next) {
            if (g->level >= 0)
                continue;

            // find the largest input level, or stop if an input has no level yet
            int max_input = -1;
            int ready = 1;
            for (int i = 0; i < g->nfanin; i++) {
                if (g->fanin[i]->level < 0) {
                    ready = 0;
                    break;
                }
                if (g->fanin[i]->level > max_input)
                    max_input = g->fanin[i]->level;
            }

            if (ready) {
                g->level = max_input + 1;
                if (g->level > highest)
                    highest = g->level;
                changed = 1;
            }
        }
    } while (changed);

    int failed = 0;
    for (Gate *g = first_gate; g != NULL; g = g->next) {
        if (g->level < 0) {
            fprintf(stderr, "error: gate %s has no level (it is in a loop with no dff)\n", g->name);
            failed = 1;
        }
    }
    if (failed)
        return -1;

    // number the gates 1, 2, 3, ... in list order; these numbers are used in the fanin/fanout lists
    int id = 1;
    for (Gate *g = first_gate; g != NULL; g = g->next)
        g->id = id++;

    return highest;
}

// part d.1: prints how many gates were assigned to each level
void print_level_counts(void)
{
    int highest = 0;
    for (Gate *g = first_gate; g != NULL; g = g->next)
        if (g->level > highest)
            highest = g->level;

    printf("number of gates at each level:\n");
    for (int n = 0; n <= highest; n++) {
        int count = 0;
        for (Gate *g = first_gate; g != NULL; g = g->next)
            if (g->level == n)
                count++;
        printf("level %d: %d\n", n, count);
    }
}

// part d.2: prints the circuit in the intermediate file format.
// first line: number of gates, inputs, outputs, flip-flops.
// then one line per gate:
// gatetype output gatelevel #fanin fanin... #fanout fanout... gatename
void print_circuit(void)
{
    printf("intermediate file (gate types: 0 input, 1 buf, 2 not, 3 and, 4 nand, 5 or, 6 nor, 7 xor, 8 xnor, 9 dff):\n");
    printf("%d %d %d %d\n", num_gates, num_inputs, num_outputs, num_dffs);
    for (Gate *g = first_gate; g != NULL; g = g->next) {
        printf("%d %d %d", g->type, g->is_output, g->level);
        printf(" %d", g->nfanin);
        for (int i = 0; i < g->nfanin; i++)
            printf(" %d", g->fanin[i]->id);
        printf(" %d", g->nfanout);
        for (int i = 0; i < g->nfanout; i++)
            printf(" %d", g->fanout[i]->id);
        printf(" %s\n", g->name);
    }
}

// frees every gate, name and table entry
void free_circuit(void)
{
    Gate *next;
    for (Gate *g = first_gate; g != NULL; g = next) {
        next = g->next;
        for (int i = 0; i < g->nin_nets; i++)
            free(g->in_nets[i]);
        free(g->in_nets);
        free(g->fanin);
        free(g->fanout);
        free(g->name);
        free(g->net);
        free(g);
    }
    for (int i = 0; i < TABLE_SIZE; i++) {
        Entry *nextentry;
        for (Entry *e = table[i]; e != NULL; e = nextentry) {
            nextentry = e->next;
            free(e);
        }
        table[i] = NULL;
    }
    for (int i = 0; i < num_output_names; i++)
        free(output_names[i]);
    free(output_names);
    forget_names();
    free(names);

    // reset everything so another circuit file can be read afterwards
    first_gate = last_gate = NULL;
    names = output_names = NULL;
    num_output_names = 0;
    num_gates = num_inputs = num_outputs = num_dffs = 0;
}
