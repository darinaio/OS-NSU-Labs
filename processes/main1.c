#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int global_init = 10;

int main() {
    int local_init = 20;
    printf("PID: %d\n", getpid());
    printf("global_init:  %d  %p\n", global_init, (void*)&global_init);
    printf("local_init:   %d  %p\n", local_init,  (void*)&local_init);
    sleep(15);
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        exit(EXIT_FAILURE);
    } else if (pid == 0) {
        // Дочерний процесс
        printf("\nChild process:\n");
        printf("Child PID: %d\n", getpid());
        printf("Parent PID: %d\n", getppid());
        printf("global_init in child:  %d   %p\n", global_init, (void*)&global_init);
        printf("local_init in child:   %d   %p\n", local_init,  (void*)&local_init);
        sleep(15);

        global_init = 30;
        local_init = 40;
        sleep(15);

        printf("Modified global_init in child:  %d  %p\n", global_init, (void*)&global_init);
        printf("Modified local_init in child:   %d  %p\n", local_init,  (void*)&local_init);
        exit(5);
    
    } else {
        // Родительский процесс
        printf("\nParent process (after fork), child PID = %d\n", pid);
        printf("global_init in parent: %d   %p\n", global_init, (void*)&global_init);
        printf("local_init in parent:  %d   %p\n", local_init,  (void*)&local_init);
        sleep(40);

        int status;
        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            exit(EXIT_FAILURE);
        }
        if (WIFEXITED(status)) {
            printf("Child exited normally with code = %d\n", WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("Child was terminated by signal %d\n", WTERMSIG(status));
        } else {
            printf("Child terminated abnormally\n");
        }
        sleep(15);
    }

    return 0;
}
