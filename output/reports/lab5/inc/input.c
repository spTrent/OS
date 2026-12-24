#include <stdio.h>
#include <stdlib.h>
#include "functions.h"

int run(float (*e)(int), int *(*sort)(int *), int can_switch) {
    int cmd;
    while (scanf("%d", &cmd) == 1) {
        if (cmd == 0 && can_switch)
            return 1;

        if (cmd == 1) {
            int x;
            if (scanf("%d", &x) != 1)
                return 0;
            if (x <= 0)
                puts("x must be positive");
            else
                printf("%.8f\n", e(x));
        } else if (cmd == 2) {
            int n;
            if (scanf("%d", &n) != 1)
                return 0;
            if (n <= 0) {
                puts("n must be positive");
                continue;
            }
            int *a = malloc(((size_t)n + 1) * sizeof(int));
            if (!a) {
                perror("malloc");
                return -1;
            }
            a[0] = n;
            for (int i = 0; i < n; i++) {
                if (scanf("%d", &a[i + 1]) != 1) {
                    free(a);
                    return 0;
                }
            }
            a = sort(a);
            for (int i = 0; i < n; i++)
                printf("%d ", a[i + 1]);
            puts("");
            free(a);
        }
    }
    return 0;
}
