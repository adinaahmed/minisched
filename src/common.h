/*
 * common.h
 * Things shared by the scheduler program and the report program.
 * The report program only needs to know how the shared memory looks.
 */

#ifndef COMMONH
#define COMMONH

#define MAXJOBS 50          /* maximum jobs in one input file          */
#define MAXALGOS 5          /* FCFS, SJF, SRTF, RR and Priority        */
#define STARVELIMIT 10      /* waiting this many units in a row = starving */

#define SHMNAME "/minischedshm"   /* name of POSIX shared memory      */
#define SEMNAME "/minischedsem"   /* name of POSIX named semaphore    */

/* final result of one job */
struct JobResult {
    char id[16];
    int arrival;
    int burst;
    int priority;
    int completion;
    int turnaround;
    int waiting;
    int response;
    int starved;            /* 1 if a starvation warning was shown */
};

/* final result of one algorithm */
struct AlgoResult {
    char name[32];
    int jobCount;
    struct JobResult jobs[MAXJOBS];
    double avgWaiting;
    double avgTurnaround;
    double avgResponse;
    int switches;
};

/* everything that is put in shared memory */
struct SharedData {
    int algoCount;
    int hasPriority;
    struct AlgoResult algos[MAXALGOS];
};

#endif
