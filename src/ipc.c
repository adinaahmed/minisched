/*
 * ipc.c  -  Part 5 (logger process) and Part 6 (shared memory report)
 * Scheduler side of the communication with the two child processes.
 */

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "scheduler.h"

static int logFd = -1;               /* write end of the pipe          */
static pid_t loggerPid = -1;
static pid_t reportPid = -1;
static struct SharedData *shared = NULL;
static sem_t *readySem = NULL;       /* 0 at start, 1 when data ready  */


/* ---------- Part 5: logger ---------- */

/* creates the pipe and starts the logger process */
void startLogger(char *program)
{
    int fd[2];

    if (pipe(fd) == -1) {
        perror("pipe");
        exit(1);
    }

    fflush(stdout);                  /* so the child does not print our old output */
    loggerPid = fork();
    if (loggerPid == -1) {
        perror("fork");
        exit(1);
    }

    if (loggerPid == 0) {
        /* child = logger */
        close(fd[1]);                /* logger never writes to the pipe   */
        dup2(fd[0], 0);              /* read end becomes standard input   */
        close(fd[0]);                /* not needed any more after dup2    */
        execl(program, "logger", (char *)NULL);
        perror("exec logger");
        _exit(1);
    }

    /* parent = scheduler */
    close(fd[0]);                    /* scheduler never reads from the pipe */
    logFd = fd[1];
}

/* sends one event line to the logger through the pipe */
void sendLog(char *message)
{
    pthread_mutex_lock(&printLock);
    if (logFd != -1) {
        if (write(logFd, message, strlen(message)) == -1 || write(logFd, "\n", 1) == -1)
            perror("write to logger");
    }
    pthread_mutex_unlock(&printLock);
}

/* closing the write end gives EOF to the logger, then we wait for it */
void stopLogger(void)
{
    close(logFd);
    logFd = -1;
    waitpid(loggerPid, NULL, 0);     /* no zombie */
}


/* ---------- Part 6: shared memory + report ---------- */

/* creates the shared memory segment and the named semaphore */
void setupShared(void)
{
    int fd;

    /* remove old ones in case a previous run crashed */
    shm_unlink(SHMNAME);
    sem_unlink(SEMNAME);

    fd = shm_open(SHMNAME, O_CREAT | O_RDWR, 0600);
    if (fd == -1) {
        perror("shm_open");
        exit(1);
    }
    if (ftruncate(fd, sizeof(struct SharedData)) == -1) {
        perror("ftruncate");
        exit(1);
    }
    shared = mmap(NULL, sizeof(struct SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shared == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    close(fd);                       /* mapping stays after closing fd */

    readySem = sem_open(SEMNAME, O_CREAT, 0600, 0);
    if (readySem == SEM_FAILED) {
        perror("sem_open");
        exit(1);
    }
}

/* starts the report program now; it will wait on the semaphore */
void startReport(char *program)
{
    fflush(stdout);
    reportPid = fork();
    if (reportPid == -1) {
        perror("fork");
        exit(1);
    }
    if (reportPid == 0) {
        execl(program, "report", (char *)NULL);
        perror("exec report");
        _exit(1);
    }
}

/* copies the final metrics into shared memory and wakes the report */
void writeShared(void)
{
    memcpy(shared, &results, sizeof(struct SharedData));
    fflush(stdout);
    sem_post(readySem);              /* data is ready now */
}

/* waits for the report, then removes shared memory and semaphore */
void finishReport(void)
{
    waitpid(reportPid, NULL, 0);     /* no zombie */

    munmap(shared, sizeof(struct SharedData));
    sem_close(readySem);
    sem_unlink(SEMNAME);
    shm_unlink(SHMNAME);
}
