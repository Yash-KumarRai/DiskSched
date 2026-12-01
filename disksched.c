/*
 * ============================================================
 *  DiskSched: Disk Scheduling Algorithms Visualizer
 * ============================================================
 *  Algorithms : FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK
 *  Output     : visit order, total head movement, average seek
 *               per request, best algorithm, and movement_data.csv
 *               (used by disksched.py to draw the graphs)
 *
 *  Conventions used in this program
 *    - Direction: 1 = Right (towards higher tracks), 0 = Left
 *    - SCAN / C-SCAN always travel to the physical end of the disk
 *    - LOOK / C-LOOK turn around at the last pending request
 *    - The return jump in C-SCAN / C-LOOK IS counted as head movement
 *    - SSTF ties are resolved in favour of the earlier request
 * 
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX        100   /* maximum number of requests            */
#define NUM_ALGOS  6     /* FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK */


/* ------------------------------------------------------------
 * Result: everything we need to remember about one algorithm
 * ------------------------------------------------------------ */
typedef struct {
    char name[20];          /* algorithm name                   */
    int  seq[MAX + 5];      /* tracks visited, in order         */
    int  count;             /* number of entries in seq         */
    int  total;             /* total head movement              */
} Result;


/* ============================================================
 *  HELPER FUNCTIONS
 * ============================================================ */

/* Sort an array in ascending order (bubble sort) */
void sort(int a[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (a[j] > a[j + 1]) {
                int t = a[j];
                a[j] = a[j + 1];
                a[j + 1] = t;
            }
        }
    }
}

/*
 * Split the sorted requests into two groups around the head:
 *   left  = tracks the head reaches when moving left
 *   right = tracks the head reaches when moving right
 *
 * A request exactly at the head position belongs to the group the
 * head is moving towards, so it is served immediately (distance 0).
 */
void split(int req[], int n, int head, int dir,
           int left[], int *l, int right[], int *r) {
    int a[MAX];
    *l = 0;
    *r = 0;

    for (int i = 0; i < n; i++) a[i] = req[i];
    sort(a, n);

    for (int i = 0; i < n; i++) {
        int goesLeft = (dir == 1) ? (a[i] <  head)    /* moving right */
                                  : (a[i] <= head);   /* moving left  */
        if (goesLeft) left[(*l)++]  = a[i];
        else          right[(*r)++] = a[i];
    }
}

/* Append a track to the visit order, skipping an immediate repeat
 * (e.g. a request on track 199 when the head is already there). */
void visit(Result *res, int track) {
    if (res->count > 0 && res->seq[res->count - 1] == track) return;
    res->seq[res->count++] = track;
}

/* Compute total head movement for the recorded visit order */
void movement(Result *res, int head) {
    res->total = 0;
    for (int i = 0; i < res->count; i++) {
        res->total += abs(head - res->seq[i]);
        head = res->seq[i];
    }
}


/* ============================================================
 *  SCHEDULING ALGORITHMS
 * ============================================================ */

/* FCFS: serve requests in the order they arrive */
void FCFS(int req[], int n, int head, Result *r) {
    r->count = n;
    for (int i = 0; i < n; i++) r->seq[i] = req[i];
    movement(r, head);
}

/* SSTF: always serve the closest pending request next */
void SSTF(int req[], int n, int head, Result *r) {
    int used[MAX] = {0};
    int cur = head;
    r->count = 0;

    for (int i = 0; i < n; i++) {
        int min = 999999, k = -1;

        for (int j = 0; j < n; j++) {
            if (!used[j] && abs(cur - req[j]) < min) {
                min = abs(cur - req[j]);
                k = j;
            }
        }

        used[k] = 1;
        r->seq[r->count++] = req[k];
        cur = req[k];
    }
    movement(r, head);
}

/* SCAN (elevator): sweep to the disk end, then reverse */
void SCAN(int req[], int n, int head, int size, int dir, Result *r) {
    int left[MAX], right[MAX], l, rr;
    split(req, n, head, dir, left, &l, right, &rr);
    r->count = 0;

    if (dir == 1) {                                   /* moving right */
        for (int i = 0; i < rr; i++)     visit(r, right[i]);
        visit(r, size - 1);                           /* go to the end */
        for (int i = l - 1; i >= 0; i--) visit(r, left[i]);
    } else {                                          /* moving left  */
        for (int i = l - 1; i >= 0; i--) visit(r, left[i]);
        visit(r, 0);                                  /* go to the end */
        for (int i = 0; i < rr; i++)     visit(r, right[i]);
    }
    movement(r, head);
}

/* C-SCAN: sweep to the disk end, jump to the other end, sweep again */
void CSCAN(int req[], int n, int head, int size, int dir, Result *r) {
    int left[MAX], right[MAX], l, rr;
    split(req, n, head, dir, left, &l, right, &rr);
    r->count = 0;

    if (dir == 1) {                                   /* moving right */
        for (int i = 0; i < rr; i++) visit(r, right[i]);
        visit(r, size - 1);
        visit(r, 0);                                  /* return jump   */
        for (int i = 0; i < l; i++)  visit(r, left[i]);
    } else {                                          /* moving left  */
        for (int i = l - 1; i >= 0; i--) visit(r, left[i]);
        visit(r, 0);
        visit(r, size - 1);                           /* return jump   */
        for (int i = rr - 1; i >= 0; i--) visit(r, right[i]);
    }
    movement(r, head);
}

/* LOOK: like SCAN, but reverse at the last request instead of the end */
void LOOK(int req[], int n, int head, int dir, Result *r) {
    int left[MAX], right[MAX], l, rr;
    split(req, n, head, dir, left, &l, right, &rr);
    r->count = 0;

    if (dir == 1) {
        for (int i = 0; i < rr; i++)     visit(r, right[i]);
        for (int i = l - 1; i >= 0; i--) visit(r, left[i]);
    } else {
        for (int i = l - 1; i >= 0; i--) visit(r, left[i]);
        for (int i = 0; i < rr; i++)     visit(r, right[i]);
    }
    movement(r, head);
}

/* C-LOOK: like C-SCAN, but jump from the last request to the first */
void CLOOK(int req[], int n, int head, int dir, Result *r) {
    int left[MAX], right[MAX], l, rr;
    split(req, n, head, dir, left, &l, right, &rr);
    r->count = 0;

    if (dir == 1) {
        for (int i = 0; i < rr; i++) visit(r, right[i]);
        for (int i = 0; i < l; i++)  visit(r, left[i]);
    } else {
        for (int i = l - 1; i >= 0; i--)  visit(r, left[i]);
        for (int i = rr - 1; i >= 0; i--) visit(r, right[i]);
    }
    movement(r, head);
}


/* ============================================================
 *  INPUT / OUTPUT HELPERS
 * ============================================================ */

/* Read one integer safely; exit with a message if input is not a number */
int readInt(const char *prompt) {
    int value;

    printf("%s", prompt);
    if (scanf("%d", &value) != 1) {
        printf("Invalid input: please enter a whole number.\n");
        exit(1);
    }
    return value;
}

/* Fill the request queue with random tracks */
void randomRequests(int req[], int n, int size) {
    for (int i = 0; i < n; i++) req[i] = rand() % size;
}

/* Print one algorithm's result on a single line */
void display(Result r, int n) {
    printf("%-8s | ", r.name);
    for (int i = 0; i < r.count; i++) printf("%d ", r.seq[i]);
    printf("\n         | Total Movement: %d   Average per request: %.2f\n\n",
           r.total, (double)r.total / n);
}

/* Save every algorithm's path to a CSV file for plot_chart.py.
 * Step 0 is the starting head position. */
void exportCSV(Result res[], int head) {
    FILE *fp = fopen("movement_data.csv", "w");

    if (!fp) {
        printf("Unable to create CSV file.\n");
        return;
    }

    fprintf(fp, "Algorithm,Step,Track\n");
    for (int i = 0; i < NUM_ALGOS; i++) {
        fprintf(fp, "%s,0,%d\n", res[i].name, head);
        for (int j = 0; j < res[i].count; j++) {
            fprintf(fp, "%s,%d,%d\n", res[i].name, j + 1, res[i].seq[j]);
        }
    }

    fclose(fp);
    printf("Graph data saved to movement_data.csv (run disksched.py to see the charts)\n");
}


/* ============================================================
 *  MAIN
 * ============================================================ */
int main() {
    int req[MAX], n, head, size, dir, choice;
    Result r[NUM_ALGOS];

    srand((unsigned)time(NULL));

    /* ---------- 1. Read input ---------- */
    printf("=== Disk Scheduling Visualizer ===\n");
    printf("1. Manual Requests\n2. Random Requests\n");
    choice = readInt("Choice: ");

    size = readInt("Disk size (number of tracks): ");
    head = readInt("Initial head position: ");
    n    = readInt("Number of requests (1-100): ");

    if (size <= 0 || head < 0 || head >= size || n < 1 || n > MAX) {
        printf("Invalid input: check disk size, head position and request count.\n");
        return 1;
    }

    if (choice == 1) {
        printf("Enter request queue (%d values, 0 to %d):\n", n, size - 1);
        for (int i = 0; i < n; i++) {
            req[i] = readInt("");
            if (req[i] < 0 || req[i] >= size) {
                printf("Invalid track number: %d (must be 0 to %d).\n",
                       req[i], size - 1);
                return 1;
            }
        }
    } else if (choice == 2) {
        randomRequests(req, n, size);
        printf("Random queue: ");
        for (int i = 0; i < n; i++) printf("%d ", req[i]);
        printf("\n");
    } else {
        printf("Invalid choice: enter 1 or 2.\n");
        return 1;
    }

    dir = readInt("Direction (1 = Right, 0 = Left): ");
    if (dir != 0 && dir != 1) {
        printf("Invalid direction: enter 1 for Right or 0 for Left.\n");
        return 1;
    }

    /* ---------- 2. Run all algorithms ---------- */
    snprintf(r[0].name, 20, "FCFS");
    snprintf(r[1].name, 20, "SSTF");
    snprintf(r[2].name, 20, "SCAN");
    snprintf(r[3].name, 20, "C-SCAN");
    snprintf(r[4].name, 20, "LOOK");
    snprintf(r[5].name, 20, "C-LOOK");

    FCFS (req, n, head,           &r[0]);
    SSTF (req, n, head,           &r[1]);
    SCAN (req, n, head, size, dir, &r[2]);
    CSCAN(req, n, head, size, dir, &r[3]);
    LOOK (req, n, head, dir,       &r[4]);
    CLOOK(req, n, head, dir,       &r[5]);

    /* ---------- 3. Show results ---------- */
    printf("\n--- RESULTS ---\n");
    printf("Initial Head: %d   Direction: %s\nQueue: ",
           head, dir ? "Right" : "Left");
    for (int i = 0; i < n; i++) printf("%d ", req[i]);
    printf("\n\n");

    for (int i = 0; i < NUM_ALGOS; i++) display(r[i], n);

    /* ---------- 4. Pick the best algorithm ---------- */
    int best = 0;
    for (int i = 1; i < NUM_ALGOS; i++) {
        if (r[i].total < r[best].total) best = i;
    }
    printf("Best Algorithm : %s\nMinimum Movement: %d\n\n",
           r[best].name, r[best].total);

    /* ---------- 5. Export data for the chart ---------- */
    exportCSV(r, head);
    system("python3 disksched.py");
    return 0;
}