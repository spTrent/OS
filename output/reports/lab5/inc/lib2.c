#include "functions.h"

float E(int x) {
    double sum = 1, term = 1;
    for (int i = 0; i < x; i++) {
        term /= i + 1;
        sum += term;
        if (term == 0)
            break;
    }
    return sum;
}

static void quicksort(int *a, int left, int right) {
    int i = left, j = right;
    int pivot = a[left + (right - left) / 2];

    while (i <= j) {
        while (a[i] < pivot)
            i++;
        while (a[j] > pivot)
            j--;
        if (i <= j) {
            int t = a[i];
            a[i] = a[j];
            a[j] = t;
            i++;
            j--;
        }
    }
    if (left < j)
        quicksort(a, left, j);
    if (i < right)
        quicksort(a, i, right);
}

int *Sort(int *array) {
    if (array[0] > 1)
        quicksort(array + 1, 0, array[0] - 1);
    return array;
}
