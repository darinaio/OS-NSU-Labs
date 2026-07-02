#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>

void *print_lines(void *arg) {
    int i = 0;

    while (1) {
        i++;
        //pthread_testcancel();

    }
    return NULL;
}

int main() {
    pthread_t tid;
    int err;

    err = pthread_create(&tid, NULL, print_lines, NULL);
    if (err) {
        perror("pthread_create");
        return 1;
    }
    sleep(3);

    err = pthread_cancel(tid);
    if (err) {
        perror("pthread_cancel");
        //sleep(1);
        return 1;
    }


    void *retval;
    err = pthread_join(tid, &retval);
    if (err) {
        perror("pthread_join");
        return 1;
    }

    if (retval == PTHREAD_CANCELED) {
        printf("Thread was canceled successfully.\n");
    } else {
        printf("Thread terminated normally.\n");
    }

    return 0;
}
