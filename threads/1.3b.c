#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

typedef struct
{
    int id;
    char *msg;
} my_data_t;

void *my_thread(void *arg)
{
    my_data_t *data = (my_data_t *)arg;

    printf("my_thread [%d %d %ld]: id=%d, msg=%s\n",
           getpid(), getppid(), pthread_self(),
           data->id, data->msg);
    free(data->msg);
    free(data);

    return NULL;
}

int main()
{
    pthread_t tid;
    const char *text;
    int err;

    my_data_t *data = malloc(sizeof(my_data_t));
    if (!data)
    {
        perror("malloc struct");
        return 1;
    }

    data->id = 42;

    text = "Hello from detached thread!";
    data->msg = malloc(strlen(text) + 1);
    if (!data->msg)
    {
        perror("malloc msg");
        free(data);
        return 1;
    }
    strcpy(data->msg, text);

    printf("main [%d %d %ld]: запускаю detached поток\n",
           getpid(), getppid(), pthread_self());

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    err = pthread_create(&tid, &attr, my_thread, data);
    pthread_attr_destroy(&attr);

    if (err)
    {
        fprintf(stderr, "pthread_create failed: %s\n", strerror(err));
        free(data->msg);
        free(data);
        return 1;
    }

    //sleep(1);

    printf("main завершает работу\n");
    return 0;
}
