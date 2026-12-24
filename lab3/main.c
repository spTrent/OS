#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <math.h>
#include <time.h>
#include <string.h>

double **a;
double *x;
int n;

typedef struct {
    int k;
    int start;
    int end;
} Args;

void *eliminate(void *arg) {
    Args *p = arg;
    int k = p->k;

    for (int i = p->start; i < p->end; i++) {
        double factor = a[i][k] / a[k][k];
        a[i][k] = 0;

        for (int j = k + 1; j <= n; j++) {
            a[i][j] -= factor * a[k][j];
        }
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3 || strcmp(argv[1], "-t") != 0)
        return 1;

    int threads = atoi(argv[2]);
    if (threads < 1)
        return 1;

    scanf("%d", &n);

    a = malloc(n * sizeof(double *));
    x = malloc(n * sizeof(double));

    for (int i = 0; i < n; i++) {
        a[i] = malloc((n + 1) * sizeof(double));
        for (int j = 0; j <= n; j++) {
            scanf("%lf", &a[i][j]);
        }
    }

    if (threads > n)
        threads = n;

    pthread_t *tid = malloc(threads * sizeof(pthread_t));
    Args *args = malloc(threads * sizeof(Args));

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int k = 0; k < n; k++) {
        int pivot = k;
        for (int i = k + 1; i < n; i++) {
            if (fabs(a[i][k]) > fabs(a[pivot][k]))
                pivot = i;
        }

        double *temp = a[k];
        a[k] = a[pivot];
        a[pivot] = temp;

        if (a[k][k] == 0) {
            printf("No unique solution\n");
            return 1;
        }

        int rows = n - k - 1;
        if (rows == 0)
            break;

        int count = threads;
        if (count > rows)
            count = rows;

        for (int t = 0; t < count; t++) {
            args[t].k = k;
            args[t].start = k + 1 + (long long)t * rows / count;
            args[t].end = k + 1 + (long long)(t + 1) * rows / count;
        }

        for (int t = 1; t < count; t++) {
            if (pthread_create(&tid[t], NULL, eliminate, &args[t]) != 0)
                return 1;
        }

        eliminate(&args[0]);

        for (int t = 1; t < count; t++) {
            pthread_join(tid[t], NULL);
        }
    }

    for (int i = n - 1; i >= 0; i--) {
        x[i] = a[i][n];
        for (int j = i + 1; j < n; j++) {
            x[i] -= a[i][j] * x[j];
        }
        x[i] /= a[i][i];
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time = end.tv_sec - start.tv_sec +
                  (end.tv_nsec - start.tv_nsec) / 1e9;

    for (int i = 0; i < n; i++) {
        printf("x%d = %.12g\n", i + 1, x[i]);
    }
    printf("Time: %.9f s\n", time);

    for (int i = 0; i < n; i++) {
        free(a[i]);
    }
    free(a);
    free(x);
    free(tid);
    free(args);

    return 0;
}
