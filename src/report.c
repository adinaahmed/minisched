/*
 * report.c  -  Part 6: Report process
 * Started by the scheduler with fork() + exec().
 * It opens the shared memory, waits on the semaphore until the scheduler
 * has written all the metrics, and then prints the final report.
 * The scheduler removes the shared memory and semaphore after we exit.
 */

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include "common.h"
#include "tables.h"

int main(void)
{
    int fd, i;
    struct SharedData *data;
    sem_t *readySem;

    fd = shm_open(SHMNAME, O_RDONLY, 0600);
    if (fd == -1) {
        perror("report: shm_open");
        return 1;
    }
    data = mmap(NULL, sizeof(struct SharedData), PROT_READ, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) {
        perror("report: mmap");
        return 1;
    }
    close(fd);

    readySem = sem_open(SEMNAME, 0);
    if (readySem == SEM_FAILED) {
        perror("report: sem_open");
        return 1;
    }

    sem_wait(readySem);              /* block until scheduler says "data ready" */

    printf("\n############################################################\n");
    printf("  FINAL REPORT  (report process pid %d, read from shared memory)\n", (int)getpid());
    printf("############################################################\n");

    for (i = 0; i < data->algoCount; i++) {
        /* only the Priority run shows the priority column */
        printResultTable(&data->algos[i], data->hasPriority && data->algos[i].name[0] == 'P');
    }
    if (data->algoCount > 1)
        printComparison(data);

    fflush(stdout);
    munmap(data, sizeof(struct SharedData));
    sem_close(readySem);
    return 0;
}
