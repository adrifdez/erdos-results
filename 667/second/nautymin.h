#ifndef NAUTYMIN_H
#define NAUTYMIN_H

#include <stdio.h>

typedef unsigned long setword;
typedef setword graph;
typedef int boolean;

typedef struct {
    double grpsize1;
    int grpsize2;
    int numorbits;
    int numgenerators;
    int errstatus;
    unsigned long numnodes;
    unsigned long numbadleaves;
    int maxlevel;
    unsigned long tctotal;
    unsigned long canupdates;
    unsigned long invapplics;
    unsigned long invsuccesses;
    int invarsuclevel;
} statsblk;

struct dispatchvec_opaque;

typedef struct {
    int getcanon;
    boolean digraph;
    boolean writeautoms;
    boolean writemarkers;
    boolean defaultptn;
    boolean cartesian;
    int linelength;
    FILE *outfile;
    void *userrefproc;
    void *userautomproc;
    void *userlevelproc;
    void *usernodeproc;
    void *usercanonproc;
    void *invarproc;
    int tc_level;
    int mininvarlevel;
    int maxinvarlevel;
    int invararg;
    struct dispatchvec_opaque *dispatch;
    boolean schreier;
    void *extra_options;
} optionblk;

extern struct dispatchvec_opaque dispatch_graph;
extern void densenauty(graph *g, int *lab, int *ptn, int *orbits, optionblk *options,
                       statsblk *stats, int m, int n, graph *h);

#endif
