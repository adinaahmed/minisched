/*
 * output.c  -  Part 4: Output and metrics
 * Gantt chart, per job table, averages and the comparison table.
 */

#include "scheduler.h"

/* name of the algorithm, used in tables */
char *algoName(int algo)
{
    static char name[32];

    if (algo == FCFS)      strcpy(name, "FCFS");
    else if (algo == SJF)  strcpy(name, "SJF");
    else if (algo == SRTF) strcpy(name, "SRTF");
    else if (algo == RR)   sprintf(name, "Round Robin (q = %d)", quantum);
    else                   strcpy(name, "Priority (bonus)");
    return name;
}

/* prints one line on the screen; printLock stops two threads mixing lines */
void printLine(char *message)
{
    pthread_mutex_lock(&printLock);
    printf("%s\n", message);
    fflush(stdout);
    pthread_mutex_unlock(&printLock);
}

/* shows the jobs that were read from the file */
void printJobList(void)
{
    int i;

    printf("Jobs loaded: %d (sorted by arrival time)\n", jobCount);
    printf("%-6s %-8s %-6s", "Job", "Arrival", "Burst");
    if (hasPriority)
        printf(" %-8s", "Priority");
    printf("\n");
    for (i = 0; i < jobCount; i++) {
        printf("%-6s %-8d %-6d", jobs[i].id, jobs[i].arrival, jobs[i].burst);
        if (hasPriority)
            printf(" %-8d", jobs[i].priority);
        printf("\n");
    }
}

/* prints the boxes for segments first..last-1 of the Gantt chart */
static void printGanttRow(int first, int last, int start[], int who[])
{
    int i;

    for (i = first; i < last; i++)
        printf("+-------");
    printf("+\n");

    for (i = first; i < last; i++) {
        if (who[i] == -1)
            printf("| %-6s", "IDLE");
        else
            printf("| %-6s", jobs[who[i]].id);
    }
    printf("|\n");

    for (i = first; i < last; i++)
        printf("+-------");
    printf("+\n");

    for (i = first; i < last; i++)
        printf("%-8d", start[i]);
    printf("%d\n", start[last]);
}

/* text Gantt chart made from gantt[] (one entry per time unit) */
void printGantt(void)
{
    int start[MAXTIME + 1];
    int who[MAXTIME];
    int count = 0;
    int t, i;

    /* join equal neighbour units into one segment */
    for (t = 0; t < endTime; t++) {
        if (t == 0 || gantt[t] != gantt[t - 1]) {
            start[count] = t;
            who[count] = gantt[t];
            count++;
        }
    }
    start[count] = endTime;

    printf("\nGantt chart (%s):\n", algoName(algorithm));
    for (i = 0; i < count; i = i + 10) {      /* 10 boxes per row */
        if (i + 10 < count)
            printGanttRow(i, i + 10, start, who);
        else
            printGanttRow(i, count, start, who);
    }

    printf("Arrivals:");
    for (i = 0; i < jobCount; i++)
        printf(" %s(t=%d)", jobs[i].id, jobs[i].arrival);
    printf("\n");
}

/* calculates the metrics of the run that just ended and stores them */
void saveResults(int algo)
{
    struct AlgoResult *r = &results.algos[results.algoCount];
    double totalWaiting = 0, totalTurnaround = 0, totalResponse = 0;
    int i;

    strcpy(r->name, algoName(algo));
    r->jobCount = jobCount;
    r->switches = switchCount;

    for (i = 0; i < jobCount; i++) {
        strcpy(r->jobs[i].id, jobs[i].id);
        r->jobs[i].arrival = jobs[i].arrival;
        r->jobs[i].burst = jobs[i].burst;
        r->jobs[i].priority = jobs[i].priority;
        r->jobs[i].completion = jobs[i].completion;
        r->jobs[i].turnaround = jobs[i].completion - jobs[i].arrival;
        r->jobs[i].waiting = r->jobs[i].turnaround - jobs[i].burst;
        r->jobs[i].response = jobs[i].firstStart - jobs[i].arrival;
        r->jobs[i].starved = jobs[i].starved;

        totalTurnaround += r->jobs[i].turnaround;
        totalWaiting += r->jobs[i].waiting;
        totalResponse += r->jobs[i].response;
    }

    r->avgTurnaround = totalTurnaround / jobCount;
    r->avgWaiting = totalWaiting / jobCount;
    r->avgResponse = totalResponse / jobCount;
    results.algoCount++;
}
