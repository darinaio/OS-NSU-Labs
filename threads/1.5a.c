#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

volatile sig_atomic_t sigint_received = 0;

void sigint_handler(int signo) {
    printf("Thread SIGINT: Caught SIGINT (%d)\n", signo);
    sigint_received = 1;  // ставим флаг для выхода из цикла
}

void *thread_block_all(void *arg) {
    sigset_t set;
    sigfillset(&set);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    for (int i = 0; i < 5; i++) {
        printf("Thread BLOCK_ALL: still alive (%d)\n", i+1);
        sleep(1);
    }

    printf("Thread BLOCK_ALL: exiting after timer\n");
    return NULL;
}

void *thread_handle_sigint(void *arg) {
    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    pthread_sigmask(SIG_UNBLOCK, &set, NULL);

    while (!sigint_received) {
        printf("Thread SIGINT: alive\n");
        sleep(1);
    }

    return NULL;
}

void *thread_sigwait_sigquit(void *arg) {
    sigset_t set;
    int signo;
    sigemptyset(&set);
    sigaddset(&set, SIGQUIT);

    printf("Thread SIGQUIT: waiting for SIGQUIT...\n");
    sigwait(&set, &signo);

    printf("Thread SIGQUIT: Caught SIGQUIT (%d)\n", signo);
    return NULL;
}

int main() {
    pthread_t t_block, t_sigint, t_sigquit;

    sigset_t set;
    sigfillset(&set);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

     int err;
    if ((err = pthread_create(&t_block, NULL, thread_block_all, NULL)) != 0) {
        fprintf(stderr, "pthread_create BLOCK thread failed: %s\n", strerror(err));
        exit(EXIT_FAILURE);
    }

    if ((err = pthread_create(&t_sigint, NULL, thread_handle_sigint, NULL)) != 0) {
        fprintf(stderr, "pthread_create SIGINT thread failed: %s\n", strerror(err));
        exit(EXIT_FAILURE);
    }

    if ((err = pthread_create(&t_sigquit, NULL, thread_sigwait_sigquit, NULL)) != 0) {
        fprintf(stderr, "pthread_create SIGQUIT thread failed: %s\n", strerror(err));
        exit(EXIT_FAILURE);
    }

    sleep(3);

    /*printf("Main: sending SIGINT to SIGINT thread\n");
    pthread_kill(t_sigint, SIGINT);

    printf("Main: sending SIGQUIT to SIGQUIT thread\n");
    pthread_kill(t_sigquit, SIGQUIT);

    printf("Main: sending SIGTERM to BLOCK_ALL thread\n");
    pthread_kill(t_block, SIGTERM);*/

    void *res;
    pthread_join(t_block, &res);
    pthread_join(t_sigint, &res);
    pthread_join(t_sigquit, &res);

    printf("Main: all threads joined\n");
    return 0;
}
