#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>

void *my_thread(void *arg) {
    printf("my_thread tid: %ld\n", pthread_self());
    return NULL;
}

int main() {
    pthread_t tid;
    int err;
    pthread_attr_t attr;
    int i = 0;

    printf("main [%d %d %d]: Hello from main!\n", getpid(), getppid(), gettid());
    //sleep(15);

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    while(1){
         err = pthread_create(&tid, &attr, my_thread, NULL);
    if (err) {
        printf("main: pthread_create() failed: %s\n", strerror(err));
        return -1;
    }
    else{
        i++;
        printf("i = %d\n", i);
    }
    }
   
    return 0;
}
