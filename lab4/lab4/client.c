#include <stdio.h>
#include <stdlib.h>
#include "threadpool.h"

struct data {
    int a;
    int b;
};

void add(void *param) {
    struct data *temp = (struct data*)param;
    printf("I add two values %d and %d result = %d\n", temp->a, temp->b, temp->a + temp->b);
    free(temp);
}

int main(void) {
    pool_init();

    int pairs[5][2] = {
        {5, 10},
        {1, 2},
        {3, 4},
        {10, 20},
        {7, 8}
    };

    for (int i = 0; i < 5; i++) {
        struct data *d = malloc(sizeof(struct data));
        d->a = pairs[i][0];
        d->b = pairs[i][1];
        pool_submit(add, d);
    }

    pool_shutdown();
    return 0;
}