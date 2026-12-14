# MiniSched

A small, live CPU scheduler written in C for Linux. Every job runs as a real thread, and a dispatcher decides
which thread may use the "CPU" at each moment using semaphores. A logger process receives events through a pipe,
and a report process reads the final results from shared memory.

Operating Systems Lab project.

## Features

- **Algorithms:** FCFS, SJF, SRTF, Round Robin, and Priority (non-preemptive)
- **Live execution:** one thread per job, an arrival thread, and a dispatcher that hands over the CPU with semaphores
- **Output:** text Gantt chart (with IDLE), per-job metrics, averages, and a comparison table of all algorithms
- **Logger process:** `pipe()` + `fork()` + `dup2()` + `exec()`; events are written to `schedule.log`
- **Report process:** `fork()` + `exec()`; reads the results from POSIX shared memory after a semaphore says they are ready
- **Starvation demo:** live warning when a job waits too long under SJF, SRTF or Priority
- **Input checking:** missing or empty file, negative numbers, duplicate IDs, letters, missing values

## Build

Needs Linux (or WSL / a Linux VM) with `gcc` and `make`.

```bash
make
```

## Run

```bash
./scheduler <input_file> <algorithm> [quantum]
# algorithm: fcfs | sjf | srtf | rr | prio | all
```

Examples:

```bash
./scheduler inputs/jobs1.txt rr 2      # Round Robin, quantum 2
./scheduler inputs/jobs1.txt all 2     # every algorithm + comparison table
./scheduler inputs/jobs5.txt prio      # priority scheduling
./scheduler inputs/jobs6.txt sjf       # starvation demo
cat schedule.log                       # events written by the logger process
```

Input file format (one job per line, `#` lines are comments):

```
# id  arrival  burst  [priority]
P1    0        5
P2    1        3
P3    2        8
```

## Example output (Round Robin, q = 2, `inputs/jobs1.txt`)

```
+-------+-------+-------+-------+-------+-------+-------+-------+
| P1    | P2    | P3    | P1    | P2    | P3    | P1    | P3    |
+-------+-------+-------+-------+-------+-------+-------+-------+
0       2       4       6       8       9       11      12      16

Job      Arrival  Burst  Completion  Turnaround  Waiting  Response
P1       0        5      12          12          7        0
P2       1        3      9           8           5        1
P3       2        8      16          14          6        2
Average                              11.33       6.00     1.00
Context switches: 7
```

## Project structure

```
src/
  scheduler.c   main(), dispatcher, job threads, arrival thread
  jobs.c        reading and checking the input file
  algorithms.c  ready queue and the rule of each algorithm
  output.c      Gantt chart and metrics
  tables.c      result and comparison tables (shared with report)
  ipc.c         pipe/logger and shared memory/report setup
  logger.c      logger program
  report.c      report program
  common.h      shared memory layout
  scheduler.h   job structure, globals, function list
inputs/         test files (inputs/bad/ has wrong files for error handling)
results.txt     comparison table for every input file
README.txt      full project documentation (synchronisation tools, assumptions, limitations)
```

## Team

| Name | Roll No | Parts |
|---|---|---|
| Hifsa Khattak | 24i-2511 | Job table, algorithms, priority scheduling |
| Khadija Bhatti | 24i-2606 | Live execution (threads, semaphores, mutex), output and metrics |
| Adina Ahmad | 24i-2594 | Logger process, shared-memory report, starvation demo |
