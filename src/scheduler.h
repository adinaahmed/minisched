/*
 * scheduler.h
 * Job structure, global variables and function list of the scheduler.
 */

#ifndef SCHEDULERH
#define SCHEDULERH

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include "common.h"
#include "tables.h"

/* one time unit = 200 ms (usleep takes microseconds) */
#ifndef TIMEUNIT
#define TIMEUNIT 200000
#endif

#define MAXTIME 1000        /* longest schedule we allow (time units)  */

/* algorithm numbers */
#define FCFS 1
#define SJF  2
#define SRTF 3
#define RR   4
#define PRIO 5

/* one job (Part 1) */
struct Job {
    char id[16];
    int arrival;
    int burst;
    int priority;       /* only used by Priority (bonus), smaller = higher */
    int remaining;
    int firstStart;     /* -1 means never started */
    int completion;
    int readySince;     /* time it last entered the ready queue */
    int starved;        /* 1 if starvation warning already shown */
};

/* ---------- global data (defined in scheduler.c) ---------- */
extern struct Job jobs[MAXJOBS];
extern int jobCount;
extern int hasPriority;

extern int readyQueue[MAXJOBS];
extern int queueCount;

extern int clockTime;
extern int finishedCount;
extern int allArrived;
extern int switchCount;
extern int gantt[MAXTIME];
extern int endTime;

extern int algorithm;
extern int quantum;

extern pthread_mutex_t dataLock;
extern pthread_mutex_t printLock;

extern struct SharedData results;

/* ---------- jobs.c (Part 1) ---------- */
int readNumber(char *text, int *value);
int readJobs(char *fileName);
void resetJobs(void);
int comesFirst(int a, int b);

/* ---------- algorithms.c (Part 2) ---------- */
void addToQueue(int index);
void removeFromQueue(int position);
int pickPosition(void);

/* ---------- output.c (Part 4) ---------- */
char *algoName(int algo);
void printLine(char *message);
void printJobList(void);
void printGantt(void);
void saveResults(int algo);

/* ---------- ipc.c (Part 5 and Part 6) ---------- */
void startLogger(char *program);
void sendLog(char *message);
void stopLogger(void);
void setupShared(void);
void startReport(char *program);
void writeShared(void);
void finishReport(void);

#endif
