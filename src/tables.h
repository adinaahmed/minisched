/*
 * tables.h
 * Table printing used by the scheduler and by the report program.
 */

#ifndef TABLESH
#define TABLESH

#include "common.h"

void printResultTable(struct AlgoResult *r, int showPriority);
void printComparison(struct SharedData *data);

#endif
