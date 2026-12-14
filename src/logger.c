/*
 * logger.c  -  Part 5: Logger process
 * Started by the scheduler with fork() + exec().
 * Before exec, dup2() made the read end of the pipe our standard input,
 * so here we just read stdin line by line and append it to schedule.log.
 * When the scheduler closes its write end, fgets returns NULL (EOF) and we exit.
 */

#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char line[512];
    FILE *logFile;

    logFile = fopen("schedule.log", "a");
    if (logFile == NULL) {
        perror("logger: cannot open schedule.log");
        return 1;
    }

    fprintf(logFile, "[logger pid %d started]\n", (int)getpid());

    while (fgets(line, sizeof(line), stdin) != NULL) {
        fputs(line, logFile);
        fflush(logFile);
    }

    fprintf(logFile, "[logger finished]\n\n");
    fclose(logFile);
    return 0;
}
