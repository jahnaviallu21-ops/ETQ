/*
 * Emergency Triage Queue - PPS Hackathon A.Y. 2026-27
 *
 * Data structure: singly linked list kept SORTED at all times by
 *   (priority ascending, arrival time ascending, id ascending)
 * so the head of the list is always the next patient to be called.
 *
 * Assumption: priority 1 = most urgent, 3 = least urgent
 * (standard triage convention). Change URGENT_IS_LOW to 0 to flip it.
 *
 * Time: a simulated clock in minutes (global `now`), advanced by menu
 * option 5, so waits are easy to demonstrate and test.
 *
 * Wait time = (time called) - (arrival time).
 * Patients still waiting are measured up to the current clock.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 50
#define URGENT_IS_LOW 1   /* 1: priority 1 is served first */

typedef struct Patient {
    int id;
    char name[NAME_LEN];
    int priority;          /* 1..3 */
    int arrival;           /* clock value at registration */
    struct Patient *next;
} Patient;

static Patient *head = NULL;
static int next_id = 1;
static int now = 0;               /* simulated clock, minutes */
static long served_wait_total = 0;
static int served_count = 0;

/* true if a must be served before b */
static int comes_before(const Patient *a, const Patient *b) {
    if (a->priority != b->priority)
        return URGENT_IS_LOW ? a->priority < b->priority
                             : a->priority > b->priority;
    if (a->arrival != b->arrival) return a->arrival < b->arrival;
    return a->id < b->id;
}

/* insert node in its sorted position */
static void insert_sorted(Patient *p) {
    if (head == NULL || comes_before(p, head)) {
        p->next = head;
        head = p;
        return;
    }
    Patient *cur = head;
    while (cur->next != NULL && !comes_before(p, cur->next))
        cur = cur->next;
    p->next = cur->next;
    cur->next = p;
}

static int read_int(const char *prompt, int lo, int hi) {
    int v;
    char buf[64];
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof buf, stdin)) exit(0);
        if (sscanf(buf, "%d", &v) == 1 && v >= lo && v <= hi) return v;
        printf("  Please enter a number between %d and %d.\n", lo, hi);
    }
}

/* 1) register */
static void register_patient(void) {
    Patient *p = malloc(sizeof *p);
    if (!p) { puts("Out of memory."); return; }

    printf("Patient name: ");
    if (!fgets(p->name, NAME_LEN, stdin)) { free(p); return; }
    p->name[strcspn(p->name, "\n")] = '\0';
    if (p->name[0] == '\0') strcpy(p->name, "Unknown");

    p->priority = read_int("Priority (1 = urgent, 2 = medium, 3 = low): ", 1, 3);
    p->id = next_id++;
    p->arrival = now;
    p->next = NULL;
    insert_sorted(p);
    printf("Registered #%d %s (priority %d) at t=%d.\n",
           p->id, p->name, p->priority, now);
}

/* 2) call next */
static void call_next(void) {
    if (!head) { puts("No patients waiting."); return; }
    Patient *p = head;
    head = p->next;
    int wait = now - p->arrival;
    served_wait_total += wait;
    served_count++;
    printf("Calling #%d %s (priority %d) - waited %d min.\n",
           p->id, p->name, p->priority, wait);
    free(p);
}

/* 3) change priority */
static void change_priority(void) {
    if (!head) { puts("No patients waiting."); return; }
    int id = read_int("Patient id: ", 1, 1000000);

    Patient *prev = NULL, *cur = head;
    while (cur && cur->id != id) { prev = cur; cur = cur->next; }
    if (!cur) { printf("No waiting patient with id %d.\n", id); return; }

    int np = read_int("New priority (1-3): ", 1, 3);
    if (np == cur->priority) { puts("Priority unchanged."); return; }

    /* unlink, update, reinsert (arrival time is kept, so wait is fair) */
    if (prev) prev->next = cur->next; else head = cur->next;
    cur->priority = np;
    cur->next = NULL;
    insert_sorted(cur);
    printf("#%d %s is now priority %d.\n", cur->id, cur->name, np);
}

/* 4) show list and average wait */
static void show_list(void) {
    printf("\n--- Waiting list (t=%d) ---\n", now);
    if (!head) {
        puts("(empty)");
    } else {
        printf("%-4s %-4s %-20s %-4s %-8s %-6s\n",
               "Pos", "ID", "Name", "Pri", "Arrived", "Wait");
        int pos = 1;
        long total = 0;
        int n = 0;
        for (Patient *p = head; p; p = p->next, pos++) {
            int w = now - p->arrival;
            printf("%-4d %-4d %-20s %-4d %-8d %-6d\n",
                   pos, p->id, p->name, p->priority, p->arrival, w);
            total += w;
            n++;
        }
        printf("Average wait of waiting patients: %.2f min\n", (double)total / n);
    }
    if (served_count)
        printf("Average wait of served patients:  %.2f min (%d served)\n",
               (double)served_wait_total / served_count, served_count);
    else
        puts("No patients served yet.");
    puts("");
}

static void advance_clock(void) {
    int m = read_int("Minutes to advance: ", 0, 100000);
    now += m;
    printf("Clock is now t=%d.\n", now);
}

static void free_all(void) {
    while (head) { Patient *t = head; head = head->next; free(t); }
}

int main(void) {
    for (;;) {
        puts("=== Emergency Triage Queue ===");
        puts("1) Register patient");
        puts("2) Call next patient");
        puts("3) Change priority");
        puts("4) Show waiting list and average wait");
        puts("5) Advance clock");
        puts("0) Exit");
        switch (read_int("Choice: ", 0, 5)) {
            case 1: register_patient(); break;
            case 2: call_next();        break;
            case 3: change_priority();  break;
            case 4: show_list();        break;
            case 5: advance_clock();    break;
            case 0: free_all(); return 0;
        }
        puts("");
    }
}