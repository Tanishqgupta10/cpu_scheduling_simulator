/* cpu_scheduling_simulator.c
   CPU Scheduling Simulator
   Supports: FCFS, Non-preemptive SJF, Non-preemptive Priority, Round Robin
   Compile: gcc cpu_scheduling_simulator.c -o cpu_sched
   Run: ./cpu_sched
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROC 50

typedef struct {
    int pid;
    int arrival;
    int burst;
    int priority;      // lower value = higher priority (1 is highest)
    int start;
    int completion;
    int turnaround;
    int waiting;
    int remaining;     // used for RR (and could be used for preemptive)
    int done;
} Process;

void swap(Process *a, Process *b) {
    Process tmp = *a;
    *a = *b;
    *b = tmp;
}

void print_header() {
    printf("\n=== CPU Scheduling Simulator ===\n");
}

void print_table(Process procs[], int n) {
    printf("\nPID\tArr\tBurst\tPrio\tStart\tComp\tTurn\tWait\n");
    for (int i = 0; i < n; ++i) {
        printf("%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
               procs[i].pid,
               procs[i].arrival,
               procs[i].burst,
               procs[i].priority,
               procs[i].start,
               procs[i].completion,
               procs[i].turnaround,
               procs[i].waiting);
    }
}

// FCFS (First Come First Serve)
void schedule_fcfs(Process procs[], int n) {
    // Sort by arrival time, tie-breaker PID
    for (int i = 0; i < n-1; ++i)
        for (int j = i+1; j < n; ++j)
            if (procs[j].arrival < procs[i].arrival ||
               (procs[j].arrival == procs[i].arrival && procs[j].pid < procs[i].pid))
                swap(&procs[i], &procs[j]);

    int time = 0;
    double total_tat = 0, total_wt = 0;

    printf("\nGantt Chart: ");
    for (int i = 0; i < n; ++i) {
        if (time < procs[i].arrival) time = procs[i].arrival;
        procs[i].start = time;
        printf("| P%d (%d - %d) ", procs[i].pid, time, time + procs[i].burst);
        time += procs[i].burst;
        procs[i].completion = time;
        procs[i].turnaround = procs[i].completion - procs[i].arrival;
        procs[i].waiting = procs[i].start - procs[i].arrival;
        total_tat += procs[i].turnaround;
        total_wt += procs[i].waiting;
    }
    printf("|\n");

    print_table(procs, n);
    printf("\nAverage Turnaround Time = %.2f\n", total_tat / n);
    printf("Average Waiting Time    = %.2f\n", total_wt / n);
}
// Non-preemptive SJF
void schedule_sjf(Process procs[], int n) {
    // We'll simulate timeline and pick the arrived process with smallest burst
    int completed = 0, time = 0;
    double total_tat = 0, total_wt = 0;

    // Initialize done flags
    for (int i = 0; i < n; ++i) {
        procs[i].done = 0;
    }

    printf("\nGantt Chart: ");
    while (completed < n) {
        int idx = -1;
        int min_burst = 1<<30;
        for (int i = 0; i < n; ++i) {
            if (!procs[i].done && procs[i].arrival <= time) {
                if (procs[i].burst < min_burst || (procs[i].burst==min_burst && procs[i].arrival < procs[idx].arrival)) {
                    min_burst = procs[i].burst;
                    idx = i;
                }
            }
        }
        if (idx == -1) {
            // idle - no process has arrived yet
            time++;
            continue;
        }
        procs[idx].start = time;
        printf("| P%d (%d - %d) ", procs[idx].pid, time, time + procs[idx].burst);
        time += procs[idx].burst;
        procs[idx].completion = time;
        procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
        procs[idx].waiting = procs[idx].start - procs[idx].arrival;
        procs[idx].done = 1;
        completed++;
        total_tat += procs[idx].turnaround;
        total_wt += procs[idx].waiting;
    }
    printf("|\n");
    print_table(procs, n);
    printf("\nAverage Turnaround Time = %.2f\n", total_tat / n);
    printf("Average Waiting Time    = %.2f\n", total_wt / n);
}

// Non-preemptive Priority Scheduling (lower number = higher priority)
void schedule_priority(Process procs[], int n) {
    int completed = 0, time = 0;
    double total_tat = 0, total_wt = 0;

    for (int i = 0; i < n; ++i) procs[i].done = 0;

    printf("\nGantt Chart: ");
    while (completed < n) {
        int idx = -1;
        int best_prio = 1<<30;
        for (int i = 0; i < n; ++i) {
            if (!procs[i].done && procs[i].arrival <= time) {
                if (procs[i].priority < best_prio || (procs[i].priority == best_prio && procs[i].arrival < procs[idx].arrival)) {
                    best_prio = procs[i].priority;
                    idx = i;
                }
            }
        }
        if (idx == -1) {
            time++;
            continue;
        }
        procs[idx].start = time;
        printf("| P%d (%d - %d) ", procs[idx].pid, time, time + procs[idx].burst);
        time += procs[idx].burst;
        procs[idx].completion = time;
        procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
        procs[idx].waiting = procs[idx].start - procs[idx].arrival;
        procs[idx].done = 1;
        completed++;
        total_tat += procs[idx].turnaround;
        total_wt += procs[idx].waiting;
    }
    printf("|\n");
    print_table(procs, n);
    printf("\nAverage Turnaround Time = %.2f\n", total_tat / n);
    printf("Average Waiting Time    = %.2f\n", total_wt / n);
}

// Round Robin
void schedule_rr(Process procs[], int n, int quantum) {
    for (int i = 0; i < n; ++i) {
        procs[i].remaining = procs[i].burst;
        procs[i].done = 0;
        procs[i].start = -1;
    }

    int time = 0;
    int completed = 0;
    double total_tat = 0, total_wt = 0;

    printf("\nGantt Chart: ");
    // We'll simulate using a simple queue (circular) of indices
    int queue[MAX_PROC];
    int front = 0, rear = 0;
    int inqueue[MAX_PROC];
    memset(inqueue, 0, sizeof(inqueue));

    // Enqueue processes that have arrival time 0 initially
    // But to be robust we should add processes as they arrive
    // We'll proceed time unit by time unit, enqueuing newly arrived processes
    while (completed < n) {
        // enqueue any newly arrived processes
        for (int i = 0; i < n; ++i) {
            if (!inqueue[i] && !procs[i].done && procs[i].arrival <= time) {
                queue[rear++] = i;
                if (rear == MAX_PROC) rear = 0;
                inqueue[i] = 1;
            }
        }

        if (front == rear) {
            // queue empty -> no process available, move time forward
            time++;
            continue;
        }

        int idx = queue[front++];
        if (front == MAX_PROC) front = 0;
        inqueue[idx] = 0;

        if (procs[idx].start == -1) procs[idx].start = time;

        int exec = (procs[idx].remaining < quantum) ? procs[idx].remaining : quantum;
        printf("| P%d (%d - %d) ", procs[idx].pid, time, time + exec);
        procs[idx].remaining -= exec;
        time += exec;

        // enqueue new arrivals that happened during this quantum
        for (int i = 0; i < n; ++i) {
            if (!inqueue[i] && !procs[i].done && procs[i].arrival <= time) {
                queue[rear++] = i;
                if (rear == MAX_PROC) rear = 0;
                inqueue[i] = 1;
            }
        }

        if (procs[idx].remaining == 0) {
            procs[idx].completion = time;
            procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
            procs[idx].waiting = procs[idx].turnaround - procs[idx].burst;
            procs[idx].done = 1;
            completed++;
            total_tat += procs[idx].turnaround;
            total_wt += procs[idx].waiting;
        } else {
            // requeue this process at end
            queue[rear++] = idx;
            if (rear == MAX_PROC) rear = 0;
            inqueue[idx] = 1;
        }
    }
    printf("|\n");
    print_table(procs, n);
    printf("\nAverage Turnaround Time = %.2f\n", total_tat / n);
    printf("Average Waiting Time    = %.2f\n", total_wt / n);
}

void copy_processes(Process src[], Process dst[], int n) {
    for (int i = 0; i < n; ++i) dst[i] = src[i];
}

int main() {
    print_header();

    int n;
    printf("Enter number of processes (max %d): ", MAX_PROC);
    if (scanf("%d", &n) != 1 || n <= 0 || n > MAX_PROC) {
        printf("Invalid number of processes.\n");
        return 1;
    }

    Process procs[MAX_PROC], temp[MAX_PROC];
    for (int i = 0; i < n; ++i) {
        procs[i].pid = i + 1;
        printf("\nProcess P%d\n", procs[i].pid);
        printf(" Arrival time: ");
        scanf("%d", &procs[i].arrival);
        printf(" Burst time  : ");
        scanf("%d", &procs[i].burst);
        printf(" Priority (lower = higher priority): ");
        scanf("%d", &procs[i].priority);
        procs[i].start = -1;
        procs[i].completion = 0;
        procs[i].turnaround = 0;
        procs[i].waiting = 0;
        procs[i].remaining = procs[i].burst;
        procs[i].done = 0;
    }

    int choice;
    do {
        printf("\n\nSelect Scheduling Algorithm:\n");
        printf("1. FCFS\n2. Non-preemptive SJF\n3. Non-preemptive Priority\n4. Round Robin\n5. Exit\nChoice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                copy_processes(procs, temp, n);
                schedule_fcfs(temp, n);
                break;
            case 2:
                copy_processes(procs, temp, n);
                schedule_sjf(temp, n);
                break;
            case 3:
                copy_processes(procs, temp, n);
                schedule_priority(temp, n);
                break;
            case 4: {
                int quantum;
                printf("Enter time quantum: ");
                scanf("%d", &quantum);
                if (quantum <= 0) {
                    printf("Quantum must be positive.\n");
                    break;
                }
                copy_processes(procs, temp, n);
                schedule_rr(temp, n, quantum);
                break;
            }
            case 5:
                printf("Exiting...\n");
                break;
            default:
                printf("Invalid choice.\n");
        }
    } while (choice != 5);

    return 0;
}
