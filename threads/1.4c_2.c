#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

void cleanup(void *arg) {
    char *str = (char *)arg;
    printf("Cleaning up memory...\n");
    free(str);
}

void *thread_func(void *arg) {
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL); 
    pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL); //здесь делаем так чтобы отмена происходила только в точках отмены

    char *msg = malloc(64);
    if (!msg) {
        perror("malloc");
        pthread_exit(NULL);
    }
    strcpy(msg, "hello world");

    pthread_cleanup_push(cleanup, msg);

    while (1) {
        printf("%s\n", msg);       
        pthread_testcancel();   
    }

    pthread_cleanup_pop(0);    
    return NULL;
}

int main() {
    pthread_t tid;
    if (pthread_create(&tid, NULL, thread_func, NULL) != 0) {
        perror("pthread_create");
        return 1;
    }

    sleep(3);
    pthread_cancel(tid); 

    void *retval;
    pthread_join(tid, &retval);

    if (retval == PTHREAD_CANCELED) {
        printf("Thread was canceled.\n");
    } else {
        printf("Thread terminated normally.\n");
    }

    return 0;
}
