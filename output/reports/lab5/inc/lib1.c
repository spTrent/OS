#include <math.h>
#include "functions.h"

float E(int x) {
    return pow(1.0 + 1.0 / x, x);
}

int *Sort(int *array) {
    int n = array[0];
    for (int i = 1; i < n; i++) {
        for (int j = 1; j <= n - i; j++) {
            if (array[j] > array[j + 1]) {
                int t = array[j];
                array[j] = array[j + 1];
                array[j + 1] = t;
            }
        }
    }
    return array;
}
