/*
 * algorithms.c  -  Part 2: Scheduling algorithms
 * The ready queue and the rule each algorithm uses to pick the next job.
 * All these functions are called while dataLock is already locked.
 */

#include "scheduler.h"

/* puts a job at the back of the ready queue */
void addToQueue(int index)
{
    readyQueue[queueCount] = index;
    queueCount++;
    jobs[index].readySince = clockTime;
}

/* removes the job at this position and moves the rest forward */
void removeFromQueue(int position)
{
    int i;

    for (i = position; i < queueCount - 1; i++)
        readyQueue[i] = readyQueue[i + 1];
    queueCount--;
}

/*
 * Returns 1 if job a is a better choice than job b for the current algorithm.
 * SJF looks at burst, SRTF at remaining time, Priority at priority number.
 * If they are equal, the tie rule is used (earlier arrival, then smaller ID).
 */
static int isBetter(int a, int b)
{
    int valueA, valueB;

    if (algorithm == SJF) {
        valueA = jobs[a].burst;
        valueB = jobs[b].burst;
    } else if (algorithm == SRTF) {
        valueA = jobs[a].remaining;
        valueB = jobs[b].remaining;
    } else {
        valueA = jobs[a].priority;
        valueB = jobs[b].priority;
    }

    if (valueA != valueB)
        return valueA < valueB;
    return comesFirst(a, b);
}

/*
 * Returns the position (in the ready queue) of the job that should run next.
 * Returns -1 if the queue is empty.
 *   FCFS : the first job in the queue (queue is already in arrival order)
 *   RR   : the first job in the queue
 *   SJF  : shortest burst
 *   SRTF : shortest remaining time
 *   PRIO : smallest priority number
 */
int pickPosition(void)
{
    int best = 0;
    int i;

    if (queueCount == 0)
        return -1;

    if (algorithm == FCFS || algorithm == RR)
        return 0;

    for (i = 1; i < queueCount; i++) {
        if (isBetter(readyQueue[i], readyQueue[best]))
            best = i;
    }
    return best;
}
