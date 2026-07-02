#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>

void *my_thread(void *arg) {
    pthread_detach(pthread_self());
    printf("my_thread [%d %d %ld]\n", getpid(), getppid(), pthread_self());
    return NULL;
}

int main() {
    pthread_t tid;
    int err;
    void *retval;
    int i = 0;


    printf("main [%d %d %d]: Hello from main!\n", getpid(), getppid(), gettid());
    //sleep(15);

    while(1){
         err = pthread_create(&tid, NULL, my_thread, NULL);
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
