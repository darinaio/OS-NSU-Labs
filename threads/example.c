#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>


void *my_thread_1(void *arg) {
    int i = 0;
    pthread_t tid_self= pthread_self();
    printf("my_thread1 tid: %ld\n", tid_self);
    while(1){
        printf("Son i = %d\n", i);
        sleep(1);
        i++;
    }
    return NULL;
}

void *my_thread(void *arg) {
    int i = 0;
    int err;
    pthread_t tid;
    pthread_t tid_self= pthread_self();
    printf("my_thread tid: %ld\n", tid_self);

    err = pthread_create(&tid, NULL, my_thread_1, NULL);
    if (err) {
        printf("my_thread: pthread_create() failed: %s\n", strerror(err));
        exit(1);
    }
    while(i<5){
        printf("Parent i = %d\n", i);
        sleep(1);
        i++;
    }
    return NULL;
}

int main() {
    pthread_t tid;
    int err;
    void *retval;
    int i = 0;

    printf("main [%d %d %d]: Hello from main!\n", getpid(), getppid(), gettid());

    err = pthread_create(&tid, NULL, my_thread, NULL);
    if (err) {
        printf("main: pthread_create() failed: %s\n", strerror(err));
        return -1;
    }

    err = pthread_join(tid, NULL);
	if(err != 0){
		printf("main: pthread_join failed: %s\n", strerror(err));
	}
    sleep(10);
   
    return 0;
}
