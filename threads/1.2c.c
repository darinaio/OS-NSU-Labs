#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

void *my_thread(void *arg) {
    printf("my_thread [%d %d %d]: Hello from mythread!\n",
           getpid(), getppid(), gettid());

    char *buf = malloc(64);
    if (!buf) {
        perror("malloc");
        pthread_exit(NULL);
    }

    snprintf(buf, 64, "Hello world!");

    return buf; 
}

int main() {
    pthread_t tid;
    void *retval;

    printf("main [%d %d %d]: Hello from main!\n", getpid(), getppid(), gettid());

    if (pthread_create(&tid, NULL, my_thread, NULL)) {
        perror("pthread_create");
        return -1;
    }

    pthread_join(tid, &retval);

    char *result = (char *)retval;
    printf("main: поток вернул строку: %s\n", result);

    free(result);  
    return 0;
}
