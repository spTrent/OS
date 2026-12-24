#include <stdio.h>
#include <dlfcn.h>
#include "functions.h"

int main(void) {
    int version = 1;
    while (1) {
        void *lib = dlopen(version == 1 ? "./lib1.so" : "./lib2.so", RTLD_NOW);
        if (!lib) {
            fprintf(stderr, "%s\n", dlerror());
            return 1;
        }

        float (*e)(int) = dlsym(lib, "E");
        int *(*sort)(int *) = dlsym(lib, "Sort");
        int status = -1;
        if (!e || !sort) {
            fputs("dlsym: cannot load E or Sort\n", stderr);
        } else {
            printf("Library %d\n", version);
            status = run(e, sort, 1);
        }

        if (dlclose(lib) != 0) {
            fprintf(stderr, "%s\n", dlerror());
            return 1;
        }
        if (status != 1)
            return status < 0;
        version = 3 - version;
    }
}
