#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int n;
int threads;
int singular;
double *a;
pthread_barrier_t barrier;

void check(int error, const char *name)
{
    if (error != 0) {
        fprintf(stderr, "%s: %s\n", name, strerror(error));
        exit(1);
    }
}

void synchronize(void)
{
    int error = pthread_barrier_wait(&barrier);
    if (error != PTHREAD_BARRIER_SERIAL_THREAD)
        check(error, "pthread_barrier_wait");
}

void eliminate(int column, int id)
{
    for (int row = column + 1 + id; row < n; row += threads) {
        double factor = a[row * (n + 1) + column] / a[column * (n + 1) + column];
        a[row * (n + 1) + column] = 0;
        for (int j = column + 1; j <= n; j++)
            a[row * (n + 1) + j] -= factor * a[column * (n + 1) + j];
    }
}

void *worker(void *argument)
{
    int id = *(int *)argument;
    for (int column = 0; column < n; column++) {
        synchronize();
        if (singular)
            break;
        eliminate(column, id);
        synchronize();
    }
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc != 4 || strcmp(argv[1], "-t") != 0) {
        fprintf(stderr, "Usage: %s -t threads input_file\n", argv[0]);
        return 1;
    }
    char *end;
    errno = 0;
    long requested = strtol(argv[2], &end, 10);
    if (argv[2] == end || *end != '\0' || errno == ERANGE ||
        requested < 1 || requested > INT_MAX) {
        fprintf(stderr, "Thread limit must be a positive integer\n");
        return 1;
    }
    FILE *file = fopen(argv[3], "r");
    if (file == NULL) {
        perror("fopen");
        return 1;
    }
    char token[64];
    long dimension = 0;
    if (fscanf(file, "%63s", token) == 1) {
        errno = 0;
        dimension = strtol(token, &end, 10);
        if (*end != '\0' || errno == ERANGE)
            dimension = 0;
    }
    if (dimension < 1 || dimension > 10000) {
        fprintf(stderr, "Matrix size must be from 1 to 10000\n");
        fclose(file);
        return 1;
    }
    n = (int)dimension;
    a = malloc((size_t)n * (n + 1) * sizeof(double));
    double *x = malloc((size_t)n * sizeof(double));
    if (a == NULL || x == NULL) {
        perror("malloc");
        free(a);
        free(x);
        fclose(file);
        return 1;
    }
    double scale = 0;
    for (int row = 0; row < n; row++) {
        for (int j = 0; j <= n; j++) {
            double *value = &a[row * (n + 1) + j];
            if (fscanf(file, "%lf", value) != 1 || !isfinite(*value)) {
                fprintf(stderr, "Expected a finite augmented matrix\n");
                free(a);
                free(x);
                fclose(file);
                return 1;
            }
            if (j < n && fabs(*value) > scale)
                scale = fabs(*value);
        }
    }
    char extra;
    if (fscanf(file, " %c", &extra) == 1 || ferror(file)) {
        fprintf(stderr, "Invalid data after matrix\n");
        free(a);
        free(x);
        fclose(file);
        return 1;
    }
    if (fclose(file) == EOF) {
        perror("fclose");
        free(a);
        free(x);
        return 1;
    }
    threads = requested > n ? n : (int)requested;
    pthread_t *handles = malloc((size_t)threads * sizeof(pthread_t));
    int *ids = malloc((size_t)threads * sizeof(int));
    if (handles == NULL || ids == NULL) {
        perror("malloc");
        free(handles);
        free(ids);
        free(a);
        free(x);
        return 1;
    }
    struct timespec start, finish;
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime");
        return 1;
    }
    check(pthread_barrier_init(&barrier, NULL, (unsigned int)threads), "pthread_barrier_init");
    for (int id = 1; id < threads; id++) {
        ids[id] = id;
        check(pthread_create(&handles[id], NULL, worker, &ids[id]), "pthread_create");
    }
    for (int column = 0; column < n; column++) {
        int best = column;
        for (int row = column + 1; row < n; row++) {
            if (fabs(a[row * (n + 1) + column]) > fabs(a[best * (n + 1) + column]))
                best = row;
        }
        if (fabs(a[best * (n + 1) + column]) <= DBL_EPSILON * scale * n)
            singular = 1;
        if (!singular && best != column) {
            for (int j = column; j <= n; j++) {
                double temp = a[column * (n + 1) + j];
                a[column * (n + 1) + j] = a[best * (n + 1) + j];
                a[best * (n + 1) + j] = temp;
            }
        }
        synchronize();
        if (singular)
            break;
        eliminate(column, 0);
        synchronize();
    }
    for (int id = 1; id < threads; id++)
        check(pthread_join(handles[id], NULL), "pthread_join");
    check(pthread_barrier_destroy(&barrier), "pthread_barrier_destroy");
    int failed = singular;
    if (singular) {
        fprintf(stderr, "No numerically stable unique solution\n");
    } else {
        for (int row = n - 1; row >= 0; row--) {
            double value = a[row * (n + 1) + n];
            for (int j = row + 1; j < n; j++)
                value -= a[row * (n + 1) + j] * x[j];
            x[row] = value / a[row * (n + 1) + row];
            if (!isfinite(x[row]))
                failed = 1;
        }
        if (failed)
            fprintf(stderr, "Numerical overflow\n");
    }
    if (clock_gettime(CLOCK_MONOTONIC, &finish) == -1) {
        perror("clock_gettime");
        failed = 1;
    } else if (!failed) {
        double elapsed = finish.tv_sec - start.tv_sec + (finish.tv_nsec - start.tv_nsec) / 1e9;
        printf("threads=%d\ntime=%.9f\n", threads, elapsed);
        for (int row = 0; row < n; row++)
            printf("x%d=%.12g\n", row + 1, x[row]);
    }
    if (fflush(stdout) == EOF) {
        perror("fflush");
        failed = 1;
    }
    free(handles);
    free(ids);
    free(a);
    free(x);
    return failed;
}
