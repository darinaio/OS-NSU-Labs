#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

int global_var = 0; 

void *my_thread(void *arg) {
    int local_var = 0;                  
    static int static_local_var = 0;   
    const int const_local_var = 42;
    
    pthread_t created_tid = *(pthread_t *)arg;

    local_var++;        
    global_var++;        
    static_local_var++;

    printf("my_thread [%d %d %ld]: Hello from mythread!\n",
          getpid(), getppid(), pthread_self());
    printf("my_thread gettid: %d pthread_self: %ld pthread_create: %ld\n", gettid(), pthread_self(), created_tid);

    /*if (pthread_equal(pthread_self(), created_tid))
        printf("pthread_equal -> идентификаторы совпадают\n");
    else
        printf("pthread_equal -> идентификаторы не совпадают\n");*/

    printf("\n--- Addresses ---\n");
    printf("&local_var        = %p\n", (void *)&local_var);
    printf("&static_local_var = %p\n", (void *)&static_local_var);
    printf("&const_local_var  = %p\n", (void *)&const_local_var);
    printf("&global_var       = %p\n", (void *)&global_var);

    printf("\nValues: local_var=%d, static_local_var=%d, const_local_var=%d, global_var=%d\n",
           local_var, static_local_var, const_local_var, global_var);

    return NULL;
}

int main() {
    pthread_t tids[5];
    int err;
    printf("main [%d %d %d]: Hello from main!\n",
           getpid(), getppid(), gettid());
    for (int i = 0; i < 5; i++) {
        err = pthread_create(&tids[i], NULL, my_thread, &tids[i]);
        if (err) {
            printf("main: pthread_create() failed: %s\n", strerror(err));
            return -1;
        }
    }

    for (int i = 0; i < 5; i++) {
        err = pthread_join(tids[i], NULL);
        if (err != 0) {
            printf("main: pthread_join failed: %s\n", strerror(err));
        }
    }

    printf("Final global_var = %d\n", global_var);

    return 0;
}
