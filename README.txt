=====================================================================
                OS LAB PROJECT  -  MINI CPU SCHEDULER
=====================================================================

1. GROUP MEMBERS
---------------------------------------------------------------------
  Name                    Roll No        Worked on
  ----------------------  -------------  -----------------------------------------
  Hifsa Khattak           24i-2511       Part 1 (jobs.c)  + Part 2 (algorithms.c)
                                         + Bonus 1 (Priority scheduling)
  Khadija Bhatti          24i-2606       Part 3 (scheduler.c: threads, dispatcher,
                                         semaphores, mutex) + Part 4 (output.c, tables.c)
  Adina Ahmad             24i-2594       Part 5 (ipc.c pipe part, logger.c)
                                         + Part 6 (ipc.c shared memory part, report.c)
                                         + Bonus 2 (Starvation demo)

  Group leader: Hifsa Khattak (24i-2511)
  All members tested the program together and can explain every part.


2. FILES
---------------------------------------------------------------------
  src/common.h       shared memory layout (used by scheduler AND report)
  src/scheduler.h    Job structure, global variables, function list
  src/jobs.c         Part 1 - read and check input file, sort jobs
  src/algorithms.c   Part 2 - ready queue + FCFS / SJF / SRTF / RR / Priority rules
  src/scheduler.c    Part 3 - main(), dispatcher, job threads, arrival thread
  src/output.c       Part 4 - Gantt chart, metrics calculation
  src/tables.c/.h    Part 4 - result table and comparison table (also used by report)
  src/ipc.c          Part 5 + 6 - pipe/fork/dup2 for logger, shared memory for report
  src/logger.c       Part 5 - logger program (reads stdin, appends to schedule.log)
  src/report.c       Part 6 - report program (reads shared memory, prints report)
  inputs/jobs1.txt   example from the project brief
  inputs/jobs2.txt   all jobs arrive at time 0
  inputs/jobs3.txt   idle gap (CPU idle 5-9 and 15-18)
  inputs/jobs4.txt   10 unsorted jobs, algorithms give very different results
  inputs/jobs5.txt   Bonus 1: jobs with priority (4th column)
  inputs/jobs6.txt   Bonus 2: starvation demo
  inputs/bad/*.txt   wrong input files to show error handling
  results.txt        comparison table ("all" mode, q = 2) for every input file
  Makefile           builds everything with one "make"


3. HOW TO COMPILE AND RUN  (Ubuntu / any Linux)
---------------------------------------------------------------------
  Compile (gcc with -Wall -Wextra -pthread, no warnings):
      make

  Run (always from this project folder):
      ./scheduler <input_file> <algorithm> [quantum]
      algorithm : fcfs | sjf | srtf | rr | prio | all

  Examples:
      ./scheduler inputs/jobs1.txt fcfs
      ./scheduler inputs/jobs1.txt sjf
      ./scheduler inputs/jobs1.txt srtf
      ./scheduler inputs/jobs1.txt rr 2
      ./scheduler inputs/jobs1.txt all 2
      ./scheduler inputs/jobs5.txt prio          (bonus 1)
      ./scheduler inputs/jobs6.txt all 2         (bonus 2, starvation)
      ./scheduler inputs/bad/duplicate.txt fcfs  (error handling)

  See the event log:      cat schedule.log
  Make results.txt again: make results   (takes about 2 minutes)
  Remove programs + log:  make clean

  If quantum is not given for rr / all, the default quantum 2 is used.
  "all" runs FCFS, SJF, SRTF, RR (and Priority if the file has priorities)
  and prints the comparison table.


4. HOW THE PROGRAM WORKS
---------------------------------------------------------------------
  Processes:
    scheduler (parent)  -> runs the threads below
    logger    (child)   -> fork() + dup2() + exec("./logger")
    report    (child)   -> fork() + exec("./report")

  Threads inside the scheduler:
    main thread   = DISPATCHER
    arrival thread
    one job thread for every job (P1, P2, ...)

  One loop of the dispatcher = one time unit (TIMEUNIT = 200 ms):
    1. dispatcher sem_post(tickSem)  -> arrival thread wakes up and puts
       every job whose arrival time == current time into the ready queue,
       then sem_post(arrivalSem)     -> dispatcher continues.
    2. preemption check:
         RR   : quantum used up and someone is waiting -> job goes to the
                back of the queue (after the jobs that just arrived)
         SRTF : a job in the queue has strictly smaller remaining time
    3. if CPU is free, pick a job with the algorithm rule
       (if the queue is empty -> CPU IDLE for this unit)
    4. sem_post(runSem[job]) -> that job thread wakes up, prints
       "[t= 3] P2 running (remaining 2)", sleeps one time unit,
       then sem_post(doneSem).
       dispatcher sem_wait(doneSem) returns -> it decreases remaining time,
       moves the clock, records the Gantt chart and checks if job finished.
  A job thread exits after its last unit. At the end all threads are joined.

  The arrival thread is driven by the dispatcher's clock (tickSem /
  arrivalSem), so arrivals always happen at exactly the right time unit
  and the output is the same on every run (no timing luck).


5. SYNCHRONISATION TOOLS
---------------------------------------------------------------------
  Mutexes:
    dataLock   protects: jobs[] (remaining, firstStart, completion ...),
               readyQueue[] and queueCount, clockTime, finishedCount,
               allArrived, switchCount, gantt[]
    printLock  protects: the screen (printf) and the pipe to the logger,
               so lines of different threads never mix.
    Lock order is always dataLock first, then printLock (no deadlock).

  Unnamed POSIX semaphores (sem_init, inside the scheduler process):
    runSem[i]   initial value 0   job i waits here until dispatcher gives it CPU
    doneSem     initial value 0   dispatcher waits here until the job finished
                                  its time unit
    tickSem     initial value 0   arrival thread waits here for the next time unit
    arrivalSem  initial value 0   dispatcher waits here until arrivals are added

  Named POSIX semaphore (between processes):
    /minischedsem  initial value 0   report process waits here; scheduler
                                     posts it after writing shared memory

  No busy waiting: every waiting thread/process is blocked in sem_wait,
  pthread_mutex_lock, waitpid or read. usleep is used only to simulate work.

  Shared memory: POSIX (shm_open + ftruncate + mmap), name /minischedshm.
  It holds struct SharedData (see common.h): for every algorithm the per
  job metrics, the averages and the number of context switches.

  Pipe: scheduler writes event lines to the write end; the logger has the
  read end as its standard input (dup2) and appends to schedule.log.
  Unused ends are closed in both processes. At the end the scheduler closes
  the write end (logger gets EOF) and calls waitpid (no zombie).

  Clean up: all threads joined, semaphores destroyed, both children waited
  for, pipe closed, shared memory unmapped and removed (shm_unlink),
  named semaphore closed and removed (sem_unlink).


6. CONVENTIONS / ASSUMPTIONS
---------------------------------------------------------------------
  - Ties: earlier arrival first, then smaller job ID. IDs are compared so
    that P2 < P10 (shorter ID first, then alphabetical).
  - RR: a job arriving at the same moment a quantum ends enters the queue
    before the preempted job. If nobody is waiting when the quantum ends,
    the same job just continues (no preemption, no context switch).
  - SRTF: checked at every time unit; if remaining times are equal the
    running job continues.
  - IDLE is shown in the Gantt chart.
  - Context switch = CPU goes from one job directly to a different job.
    First dispatch and switches to/from IDLE are not counted.
  - Turnaround = Completion - Arrival, Waiting = Turnaround - Burst,
    Response = first time on CPU - Arrival.
  - Input lines: "id arrival burst" or "id arrival burst priority".
    Lines starting with # and empty lines are ignored. File does not need
    to be sorted.
  - Errors handled: missing file, empty file, negative numbers, duplicate
    IDs, letters instead of numbers, missing values, too many values,
    burst 0, some jobs with priority and some without, too many jobs.


7. BONUS PARTS (two done)
---------------------------------------------------------------------
  Bonus 1 - Priority scheduling (non-preemptive):
    Add a 4th column (priority) to the input. Smaller number = higher
    priority. When the CPU is free, the ready job with the smallest
    priority number is picked (ties: earlier arrival, then smaller ID).
      ./scheduler inputs/jobs5.txt prio
      ./scheduler inputs/jobs5.txt all 2   (Priority is added to the table)

  Bonus 2 - Starvation demo:
    inputs/jobs6.txt has one long job P2 (burst 12) and short jobs that
    keep arriving. SJF and SRTF always choose a short job, so P2 waits
    26 units and finishes last at t = 39. For SJF, SRTF and Priority the
    dispatcher prints a live warning when a job waits STARVELIMIT (10)
    units in a row in the ready queue:
      [t=11] !!! WARNING: P2 is starving (waiting 10 units in ready queue)
    and the job is marked "<-- STARVED" in the result table.
    With FCFS and Round Robin P2 is not starved (no warning).
      ./scheduler inputs/jobs6.txt sjf
      ./scheduler inputs/jobs6.txt rr 2


8. KNOWN LIMITATIONS
---------------------------------------------------------------------
  - Maximum 50 jobs and a schedule of at most 1000 time units.
  - Job ID at most 15 characters, one input line at most 255 characters.
  - The program must be started from the project folder (or with a path),
    because it starts ./logger and ./report from the same folder.
  - schedule.log is appended on every run (make clean removes it).
  - Priority is non-preemptive and has no aging.
