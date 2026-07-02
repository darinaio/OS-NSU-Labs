#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

typedef struct {
    int id;
    char *msg;
} my_data_t;

void *my_thread(void *arg) {
    my_data_t *data = (my_data_t *)arg;

    printf("my_thread [%d %d %d]: id=%d, msg=%s\n",
           getpid(), getppid(), gettid(),
           data->id, data->msg);

    return NULL;
}

int main() {
    pthread_t tid;
    int err;

    my_data_t *data = malloc(sizeof(my_data_t));
    if (!data) {
        perror("malloc struct");
        return 1;
    }

    data->id = 42;

    const char *src = "Hello from struct!";
    data->msg = malloc(strlen(src) + 1);
    if (!data->msg) {
        perror("malloc msg");
        free(data);
        return 1;
    }
    strcpy(data->msg, src);

    printf("main [%d %d %d]: запускаю поток\n", getpid(), getppid(), gettid());

    err = pthread_create(&tid, NULL, my_thread, data);
    if (err) {
        fprintf(stderr, "pthread_create failed: %s\n", strerror(err));
        free(data->msg);
        free(data);
        return 1;
    }

    pthread_join(tid, NULL);

    free(data->msg);
    free(data);

    return 0;
}
