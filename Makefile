# Mini CPU Scheduler - type "make" to build everything

CC = gcc
CFLAGS = -Wall -Wextra -pthread
LIBS = -lrt

all: scheduler logger report

scheduler: src/scheduler.c src/jobs.c src/algorithms.c src/output.c src/tables.c src/ipc.c src/scheduler.h src/common.h src/tables.h
	$(CC) $(CFLAGS) -o scheduler src/scheduler.c src/jobs.c src/algorithms.c src/output.c src/tables.c src/ipc.c $(LIBS)

logger: src/logger.c
	$(CC) $(CFLAGS) -o logger src/logger.c

report: src/report.c src/tables.c src/common.h src/tables.h
	$(CC) $(CFLAGS) -o report src/report.c src/tables.c $(LIBS)

# runs "all" mode on every input file and saves the comparison tables
results: all
	rm -f results.txt
	for f in inputs/jobs*.txt; do \
		echo "Input file: $$f   (quantum = 2)" >> results.txt; \
		./scheduler $$f all 2 > output.tmp; \
		sed -n '/COMPARISON TABLE/,/^=====*$$/{p;/^=====*$$/q}' output.tmp >> results.txt; \
		echo "" >> results.txt; \
	done
	rm -f output.tmp

clean:
	rm -f scheduler logger report schedule.log
