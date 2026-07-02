#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#define CHILD_PROCESS_ID 0

int main() {
    const int pid = fork();

    if (pid == CHILD_PROCESS_ID) {
        const int pid2 = fork();

        if (pid2 == CHILD_PROCESS_ID) {
            sleep(20);
            printf("%-30s%d\n", "Son", getpid());
            printf("%-30s%d\n", "Parent-1", getppid());
            fflush(stdout);
            sleep(13);
            printf("%-30s%d\n", "Parent-2", getppid());
            fflush(stdout);
            sleep(10);
            exit(5);
        }
        else {
            sleep(11);
            printf("%-30s%d\n", "Father", getpid());
            fflush(stdout);
            sleep(20);
            exit(5);
        }
    }
    else {
        printf("%-30s%d\n", "Grandfather", getpid());
        fflush(stdout);
        sleep(50);
    }

    return 0;
}
