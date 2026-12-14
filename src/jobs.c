/*
 * jobs.c  -  Part 1: Job table
 * Reads the input file, checks it for mistakes and stores the jobs.
 */

#include "scheduler.h"

/*
 * Converts text to a whole number.
 * Returns 1 if the text is a valid number, 0 if not (like "abc" or "5x").
 */
int readNumber(char *text, int *value)
{
    int i = 0;
    int sign = 1;
    int number = 0;

    if (text[0] == '-') {
        sign = -1;
        i = 1;
    }
    if (text[i] == '\0')
        return 0;

    while (text[i] != '\0') {
        if (text[i] < '0' || text[i] > '9')
            return 0;
        number = number * 10 + (text[i] - '0');
        if (number > 100000)          /* too big for this project */
            return 0;
        i++;
    }

    *value = sign * number;
    return 1;
}

/*
 * Compares two job IDs. "P2" is smaller than "P10".
 * Shorter ID is smaller, if same length then normal alphabetical order.
 */
static int compareId(char *a, char *b)
{
    int lengthA = (int)strlen(a);
    int lengthB = (int)strlen(b);

    if (lengthA != lengthB)
        return lengthA - lengthB;
    return strcmp(a, b);
}

/*
 * Tie rule from the project: the job that arrived earlier comes first,
 * if both arrived together then the smaller job ID comes first.
 * Returns 1 if job a comes before job b.
 */
int comesFirst(int a, int b)
{
    if (jobs[a].arrival != jobs[b].arrival)
        return jobs[a].arrival < jobs[b].arrival;
    return compareId(jobs[a].id, jobs[b].id) < 0;
}

/* simple bubble sort: by arrival time, then by job ID */
static void sortJobs(void)
{
    int i, j;
    struct Job temp;

    for (i = 0; i < jobCount - 1; i++) {
        for (j = 0; j < jobCount - 1 - i; j++) {
            if (comesFirst(j + 1, j)) {
                temp = jobs[j];
                jobs[j] = jobs[j + 1];
                jobs[j + 1] = temp;
            }
        }
    }
}

/*
 * Reads the job file. Every line is:  id arrival burst [priority]
 * Returns 1 if everything is fine, 0 if there was an error.
 */
int readJobs(char *fileName)
{
    FILE *file;
    char line[256];
    char id[64], first[64], second[64], third[64], extra[64];
    int lineNumber = 0;
    int fields, arrival, burst, priority, i;
    int withPriority = 0;
    int withoutPriority = 0;
    int totalTime = 0;
    int lastArrival = 0;

    file = fopen(fileName, "r");
    if (file == NULL) {
        printf("Error: cannot open file '%s' (file missing?)\n", fileName);
        return 0;
    }

    jobCount = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        lineNumber++;
        fields = sscanf(line, "%63s %63s %63s %63s %63s", id, first, second, third, extra);

        if (fields <= 0)          /* empty line */
            continue;
        if (id[0] == '#')         /* comment line */
            continue;

        if (fields < 3) {
            printf("Error (line %d): expected 'job_id arrival burst [priority]'\n", lineNumber);
            fclose(file);
            return 0;
        }
        if (fields > 4) {
            printf("Error (line %d): too many values on this line\n", lineNumber);
            fclose(file);
            return 0;
        }
        if (jobCount >= MAXJOBS) {
            printf("Error: too many jobs, maximum is %d\n", MAXJOBS);
            fclose(file);
            return 0;
        }
        if (strlen(id) > 15) {
            printf("Error (line %d): job ID '%s' is too long\n", lineNumber, id);
            fclose(file);
            return 0;
        }
        if (!readNumber(first, &arrival) || !readNumber(second, &burst)) {
            printf("Error (line %d): arrival and burst must be whole numbers\n", lineNumber);
            fclose(file);
            return 0;
        }
        if (arrival < 0 || burst < 0) {
            printf("Error (line %d): negative number is not allowed\n", lineNumber);
            fclose(file);
            return 0;
        }
        if (burst == 0) {
            printf("Error (line %d): burst time of %s must be greater than 0\n", lineNumber, id);
            fclose(file);
            return 0;
        }

        priority = 0;
        if (fields == 4) {
            if (!readNumber(third, &priority)) {
                printf("Error (line %d): priority must be a whole number\n", lineNumber);
                fclose(file);
                return 0;
            }
            if (priority < 0) {
                printf("Error (line %d): negative number is not allowed\n", lineNumber);
                fclose(file);
                return 0;
            }
            withPriority++;
        } else {
            withoutPriority++;
        }

        for (i = 0; i < jobCount; i++) {
            if (strcmp(jobs[i].id, id) == 0) {
                printf("Error (line %d): duplicate job ID '%s'\n", lineNumber, id);
                fclose(file);
                return 0;
            }
        }

        strcpy(jobs[jobCount].id, id);
        jobs[jobCount].arrival = arrival;
        jobs[jobCount].burst = burst;
        jobs[jobCount].priority = priority;
        jobCount++;

        totalTime = totalTime + burst;
        if (arrival > lastArrival)
            lastArrival = arrival;
    }
    fclose(file);

    if (jobCount == 0) {
        printf("Error: file '%s' is empty (no jobs found)\n", fileName);
        return 0;
    }
    if (withPriority > 0 && withoutPriority > 0) {
        printf("Error: either give a priority to every job or to none\n");
        return 0;
    }
    if (lastArrival + totalTime > MAXTIME) {
        printf("Error: schedule is too long (more than %d time units)\n", MAXTIME);
        return 0;
    }

    hasPriority = (withPriority > 0);
    sortJobs();
    return 1;
}

/* puts every job back to its starting state before running an algorithm */
void resetJobs(void)
{
    int i;

    for (i = 0; i < jobCount; i++) {
        jobs[i].remaining = jobs[i].burst;
        jobs[i].firstStart = -1;
        jobs[i].completion = 0;
        jobs[i].readySince = 0;
        jobs[i].starved = 0;
    }
}
