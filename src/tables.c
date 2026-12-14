/*
 * tables.c  -  Part 4 (and Part 6): printing the result tables
 * Used by BOTH the scheduler and the report program,
 * so it only needs common.h (no scheduler globals here).
 */

#include <stdio.h>
#include "common.h"
#include "tables.h"

/* per job table with averages (also used by the report program) */
void printResultTable(struct AlgoResult *r, int showPriority)
{
    int i;
    int anyStarved = 0;

    printf("\nResults for %s:\n", r->name);
    printf("%-8s %-8s %-6s", "Job", "Arrival", "Burst");
    if (showPriority)
        printf(" %-8s", "Priority");
    printf(" %-11s %-11s %-8s %-8s\n", "Completion", "Turnaround", "Waiting", "Response");

    for (i = 0; i < r->jobCount; i++) {
        printf("%-8s %-8d %-6d", r->jobs[i].id, r->jobs[i].arrival, r->jobs[i].burst);
        if (showPriority)
            printf(" %-8d", r->jobs[i].priority);
        printf(" %-11d %-11d %-8d %-8d", r->jobs[i].completion, r->jobs[i].turnaround,
               r->jobs[i].waiting, r->jobs[i].response);
        if (r->jobs[i].starved) {
            printf(" <-- STARVED");
            anyStarved = 1;
        }
        printf("\n");
    }

    printf("%-8s %-8s %-6s", "Average", "", "");
    if (showPriority)
        printf(" %-8s", "");
    printf(" %-11s %-11.2f %-8.2f %-8.2f\n", "", r->avgTurnaround, r->avgWaiting, r->avgResponse);
    printf("Context switches: %d\n", r->switches);

    if (anyStarved)
        printf("Starvation: jobs marked STARVED waited %d or more units in a row in the ready queue.\n",
               STARVELIMIT);
}

/* comparison table of the "all" mode (also used by the report program) */
void printComparison(struct SharedData *data)
{
    int i;

    printf("\n==================== COMPARISON TABLE ====================\n");
    printf("%-22s %-13s %-16s %-14s %-16s\n", "Algorithm", "Avg waiting",
           "Avg turnaround", "Avg response", "Context switches");
    for (i = 0; i < data->algoCount; i++) {
        printf("%-22s %-13.2f %-16.2f %-14.2f %-16d\n", data->algos[i].name,
               data->algos[i].avgWaiting, data->algos[i].avgTurnaround,
               data->algos[i].avgResponse, data->algos[i].switches);
    }
    printf("==========================================================\n");
}
