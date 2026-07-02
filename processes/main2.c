#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#define CHILD_PROCESS_ID 0

int main() {
    const int pid = fork();

    if (pid == CHILD_PROCESS_ID) {
        const int pid2 = fork();
        printf("watch -n 0.5 'ps -o pid,ppid,stat,cmd -p  %d,%d,%d'\n",getppid(), getpid(), pid2);
        if (pid2 == CHILD_PROCESS_ID) {
            sleep(15);
            printf("%-30s%d\n", "Son", getpid());
            printf("%-30s%d\n", "Parent-1", getppid()); //родитель для Son
            fflush(stdout);
            sleep(15);
            printf("%-30s%d\n", "Parent-2", getppid());
            fflush(stdout);
            sleep(10);
            exit(5);
        }
        else {
            sleep(11);
            printf("%-30s%d\n", "Father", getpid());
            fflush(stdout);
            sleep(15);
            exit(5);
        }
    }
    else {
        printf("%-30s%d\n", "Grandfather", getpid());
        fflush(stdout);
        sleep(40);
    }

    return 0;
}