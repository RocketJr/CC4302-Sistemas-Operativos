// Leonardo Rikhardsson
#include <pthread.h>
#include <stdio.h>
#include "sat.h"

int genParalelo(int x[], int i, int n, BoolFun f, int p);

typedef struct {
    int *x;
    int i, n;
    BoolFun f;
    int p;
    int res;
} Args;

void *thread_function(void *p) {
    Args *arg = (Args *)p;
    arg->res = genParalelo(arg->x, arg->i, arg->n, arg->f, arg->p);
    return NULL;
}

int genParalelo(int x[], int i, int n, BoolFun f, int p) {
    if (i==n) {
        return f(x);
    } else {
        int count = 0;
        if (i<p) {
            pthread_t pid;
            int new_x[n];
            for (int k = 0; k < i; k++) {
                new_x[k] = x[k];
            }
            new_x[i] = 0;
            Args args = {new_x, i + 1, n, f, p, count};
            pthread_create(&pid, NULL, thread_function, &args);
            x[i] = 1;
            int right = genParalelo(x, i + 1, n, f, p);
            pthread_join(pid, NULL);
            count = args.res + right;
        } else {
            x[i] = 0;
            int left = genParalelo(x, i + 1, n, f, p);
            x[i] = 1;
            int right = genParalelo(x, i + 1, n, f, p);
            return left + right;
        }
        return count;
    }
}

int recuento(int n, BoolFun f, int p) {
    int x[n];
    return genParalelo(x, 0, n, f, p);
}
