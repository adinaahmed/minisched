/*
 * scheduler.c  -  Part 3: Live execution  (and main)
 *
 * Threads in this program:
 *   - main thread       = the dispatcher, decides who gets the CPU
 *   - arrival thread    = puts jobs in the ready queue at their arrival time
 *   - one job thread    = for every job, runs only when dispatcher allows it
 *
 * How the clock moves (one loop of the dispatcher = one time unit):
 *   1. dispatcher posts tickSem          -> arrival thread adds jobs of time t
 *      arrival thread posts arrivalSem   -> dispatcher continues
 *   2. dispatcher checks preemption (RR quantum over / SRTF shorter job)
 *   3. dispatcher picks a job (or CPU is IDLE)
 *   4. dispatcher posts runSem[job]      -> job thread runs one time unit
 *      job thread posts doneSem          -> dispatcher updates remaining, clock
 */

#include "scheduler.h"

/* ---------- global data ---------- */
struct Job jobs[MAXJOBS];
int jobCount = 0;
int hasPriority = 0;

int readyQueue[MAXJOBS];
int queueCount = 0;

int clockTime = 0;
int finishedCount = 0;
int allArrived = 0;
int switchCount = 0;
int gantt[MAXTIME];
int endTime = 0;

int algorithm = FCFS;
int quantum = 2;

pthread_mutex_t dataLock;    /* jobs, ready queue, clock, counters, gantt  */
pthread_mutex_t printLock;   /* screen output and the pipe to the logger   */

sem_t runSem[MAXJOBS];       /* one per job, start 0: job waits for CPU    */
sem_t doneSem;               /* start 0: dispatcher waits for job's unit   */
sem_t tickSem;               /* start 0: arrival thread waits for new time */
sem_t arrivalSem;            /* start 0: dispatcher waits for arrivals     */

struct SharedData results;   /* final metrics of every algorithm run       */

static int threadIndex[MAXJOBS];


/* ---------- job thread ---------- */
void *jobThread(void *arg)
{
    int index = *(int *)arg;
    int left;
    char message[100];

    while (1) {
        sem_wait(&runSem[index]);          /* sleep until dispatcher gives CPU */

        pthread_mutex_lock(&dataLock);
        left = jobs[index].remaining;
        sprintf(message, "[t=%2d] %s running   (remaining %d)", clockTime, jobs[index].id, left);
        pthread_mutex_unlock(&dataLock);

        printLine(message);
        usleep(TIMEUNIT);                  /* simulate one time unit of work */

        sem_post(&doneSem);                /* tell dispatcher: my unit is over */

        if (left == 1)                     /* that was my last unit */
            break;
    }
    return NULL;
}


/* ---------- arrival thread ---------- */
void *arrivalThread(void *arg)
{
    int released = 0;
    int i;
    char message[100];

    (void)arg;

    while (released < jobCount) {
        sem_wait(&tickSem);                /* wait for dispatcher: new time unit */

        pthread_mutex_lock(&dataLock);
        for (i = 0; i < jobCount; i++) {
            if (jobs[i].arrival == clockTime) {
                addToQueue(i);
                released++;
                sprintf(message, "[t=%2d] %s arrived", clockTime, jobs[i].id);
                printLine(message);
                sendLog(message);
            }
        }
        if (released == jobCount)
            allArrived = 1;
        pthread_mutex_unlock(&dataLock);

        sem_post(&arrivalSem);             /* tell dispatcher: arrivals are done */
    }
    return NULL;
}


/* BONUS (starvation demo): warns when a job waits too long in the queue */
static void checkStarvation(void)
{
    int i, index, waited;
    char message[120];

    for (i = 0; i < queueCount; i++) {
        index = readyQueue[i];
        waited = clockTime - jobs[index].readySince;
        if (waited >= STARVELIMIT && jobs[index].starved == 0) {
            jobs[index].starved = 1;
            sprintf(message, "[t=%2d] !!! WARNING: %s is starving (waiting %d units in ready queue)",
                    clockTime, jobs[index].id, waited);
            printLine(message);
            sendLog(message);
        }
    }
}


/* ---------- dispatcher: runs one algorithm from start to end ---------- */
void runAlgorithm(int algo)
{
    pthread_t threads[MAXJOBS];
    pthread_t arrival;
    int current = -1;        /* job on the CPU now, -1 = nobody            */
    int lastJob = -1;        /* job that used the CPU last, -1 = idle/none */
    int used = 0;            /* time units used in this quantum (RR)       */
    int position, done, now, i;
    char message[120];

    /* reset everything for this run */
    algorithm = algo;
    resetJobs();
    queueCount = 0;
    clockTime = 0;
    finishedCount = 0;
    allArrived = 0;
    switchCount = 0;

    sem_init(&doneSem, 0, 0);
    sem_init(&tickSem, 0, 0);
    sem_init(&arrivalSem, 0, 0);
    for (i = 0; i < jobCount; i++)
        sem_init(&runSem[i], 0, 0);

    printf("\n==================== %s ====================\n", algoName(algo));
    sprintf(message, "---------- %s ----------", algoName(algo));
    sendLog(message);

    for (i = 0; i < jobCount; i++) {
        threadIndex[i] = i;
        pthread_create(&threads[i], NULL, jobThread, &threadIndex[i]);
    }
    pthread_create(&arrival, NULL, arrivalThread, NULL);

    while (1) {
        /* step 1: let the arrival thread add jobs for this time */
        pthread_mutex_lock(&dataLock);
        done = allArrived;
        pthread_mutex_unlock(&dataLock);
        if (!done) {
            sem_post(&tickSem);
            sem_wait(&arrivalSem);
        }

        pthread_mutex_lock(&dataLock);
        if (finishedCount == jobCount) {
            pthread_mutex_unlock(&dataLock);
            break;
        }
        now = clockTime;

        /* step 2: preemption */
        if (current != -1 && algo == RR && used == quantum) {
            if (queueCount > 0) {
                addToQueue(current);       /* goes behind the new arrivals */
                sprintf(message, "[t=%2d] %s preempted (quantum over)", now, jobs[current].id);
                printLine(message);
                sendLog(message);
                current = -1;
            } else {
                used = 0;                  /* nobody is waiting, keep running */
            }
        }
        if (current != -1 && algo == SRTF) {
            position = pickPosition();
            if (position != -1 && jobs[readyQueue[position]].remaining < jobs[current].remaining) {
                sprintf(message, "[t=%2d] %s preempted (%s has shorter remaining time)",
                        now, jobs[current].id, jobs[readyQueue[position]].id);
                addToQueue(current);
                printLine(message);
                sendLog(message);
                current = -1;
            }
        }

        /* step 3: pick a new job if the CPU is free */
        if (current == -1 && queueCount > 0) {
            position = pickPosition();
            current = readyQueue[position];
            removeFromQueue(position);
            used = 0;

            if (lastJob != -1 && lastJob != current) {
                switchCount++;
                sprintf(message, "[t=%2d] ---- context switch: %s -> %s ----",
                        now, jobs[lastJob].id, jobs[current].id);
                printLine(message);
                sendLog(message);
            }

            if (jobs[current].firstStart == -1) {
                jobs[current].firstStart = now;
                sprintf(message, "[t=%2d] %s started", now, jobs[current].id);
            } else {
                sprintf(message, "[t=%2d] %s resumed", now, jobs[current].id);
            }
            sendLog(message);
        }

        if (algo == SJF || algo == SRTF || algo == PRIO)
            checkStarvation();

        /* step 4a: nothing to run -> CPU is idle for one unit */
        if (current == -1) {
            gantt[now] = -1;
            lastJob = -1;
            sprintf(message, "[t=%2d] CPU idle", now);
            printLine(message);
            sendLog(message);
            pthread_mutex_unlock(&dataLock);

            usleep(TIMEUNIT);

            pthread_mutex_lock(&dataLock);
            clockTime++;
            pthread_mutex_unlock(&dataLock);
            continue;
        }

        /* step 4b: give the CPU to the job for one unit */
        gantt[now] = current;
        pthread_mutex_unlock(&dataLock);

        sem_post(&runSem[current]);        /* wake up the job thread  */
        sem_wait(&doneSem);                /* wait until unit is done */

        pthread_mutex_lock(&dataLock);
        jobs[current].remaining--;
        used++;
        clockTime++;
        lastJob = current;
        if (jobs[current].remaining == 0) {
            jobs[current].completion = clockTime;
            finishedCount++;
            sprintf(message, "[t=%2d] %s finished", clockTime, jobs[current].id);
            printLine(message);
            sendLog(message);
            current = -1;
        }
        pthread_mutex_unlock(&dataLock);
    }

    endTime = clockTime;

    /* clean up threads and semaphores of this run */
    for (i = 0; i < jobCount; i++)
        pthread_join(threads[i], NULL);
    pthread_join(arrival, NULL);

    sem_destroy(&doneSem);
    sem_destroy(&tickSem);
    sem_destroy(&arrivalSem);
    for (i = 0; i < jobCount; i++)
        sem_destroy(&runSem[i]);

    /* Part 4 output */
    saveResults(algo);
    printGantt();
    printResultTable(&results.algos[results.algoCount - 1], algo == PRIO);
}


/* makes the path of logger/report: same folder as ./scheduler */
static void makePath(char *path, char *self, char *program)
{
    char *slash;

    strcpy(path, self);
    slash = strrchr(path, '/');
    if (slash != NULL) {
        slash[1] = '\0';
        strcat(path, program);
    } else {
        strcpy(path, "./");
        strcat(path, program);
    }
}


static void showUsage(void)
{
    printf("Usage: ./scheduler <input_file> <algorithm> [quantum]\n");
    printf("  algorithm : fcfs | sjf | srtf | rr | prio | all\n");
    printf("  examples  : ./scheduler inputs/jobs1.txt fcfs\n");
    printf("              ./scheduler inputs/jobs1.txt rr 2\n");
    printf("              ./scheduler inputs/jobs1.txt all 2\n");
}


int main(int argc, char *argv[])
{
    int choice;
    char loggerPath[300];
    char reportPath[300];
    char message[300];

    if (argc < 3 || argc > 4 || strlen(argv[0]) > 250) {
        showUsage();
        return 1;
    }

    if (strcmp(argv[2], "fcfs") == 0)       choice = FCFS;
    else if (strcmp(argv[2], "sjf") == 0)   choice = SJF;
    else if (strcmp(argv[2], "srtf") == 0)  choice = SRTF;
    else if (strcmp(argv[2], "rr") == 0)    choice = RR;
    else if (strcmp(argv[2], "prio") == 0)  choice = PRIO;
    else if (strcmp(argv[2], "all") == 0)   choice = 0;
    else {
        printf("Error: unknown algorithm '%s'\n", argv[2]);
        showUsage();
        return 1;
    }

    if (argc == 4) {
        if (!readNumber(argv[3], &quantum) || quantum <= 0) {
            printf("Error: quantum must be a positive whole number\n");
            return 1;
        }
    } else if (choice == RR || choice == 0) {
        quantum = 2;
        printf("Note: no quantum given, using default quantum = 2\n");
    }

    /* Part 1 */
    if (!readJobs(argv[1]))
        return 1;

    if (choice == PRIO && !hasPriority) {
        printf("Error: prio needs a 4th column (priority) for every job in the file\n");
        return 1;
    }

    printJobList();

    /* Part 6 setup: shared memory + semaphore, report starts and waits */
    makePath(reportPath, argv[0], "report");
    makePath(loggerPath, argv[0], "logger");
    setupShared();
    startReport(reportPath);

    /* Part 5 setup: pipe + logger process */
    startLogger(loggerPath);

    pthread_mutex_init(&dataLock, NULL);
    pthread_mutex_init(&printLock, NULL);

    results.algoCount = 0;
    results.hasPriority = hasPriority;

    sprintf(message, "========== new run: file %.100s, algorithm %s ==========", argv[1], argv[2]);
    sendLog(message);

    if (choice == 0) {
        runAlgorithm(FCFS);
        runAlgorithm(SJF);
        runAlgorithm(SRTF);
        runAlgorithm(RR);
        if (hasPriority)
            runAlgorithm(PRIO);
        printComparison(&results);
    } else {
        runAlgorithm(choice);
    }

    /* Part 5 end: close pipe, wait for logger */
    stopLogger();

    /* Part 6 end: write metrics, let report print, then remove everything */
    writeShared();
    finishReport();

    pthread_mutex_destroy(&dataLock);
    pthread_mutex_destroy(&printLock);
    return 0;
}
