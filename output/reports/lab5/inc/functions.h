#pragma once

float E(int x);
int *Sort(int *array);

int run(float (*e)(int), int *(*sort)(int *), int can_switch);
