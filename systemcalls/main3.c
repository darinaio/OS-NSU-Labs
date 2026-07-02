#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>
#include <signal.h>

#define MAX_SYSCALL 548  

const char *syscall_names[MAX_SYSCALL];

void init_syscall_names() {
    memset(syscall_names, 0, sizeof(syscall_names));
    syscall_names[0] = "read";
    syscall_names[1] = "write";
    syscall_names[2] = "open";
    syscall_names[3] = "close";
    syscall_names[60] = "exit";
    syscall_names[39] = "getpid";
    syscall_names[57] = "fork";
    syscall_names[59] = "execve";
    syscall_names[62] = "kill";
    syscall_names[5] = "fstat";
    syscall_names[9] = "mmap";
    syscall_names[10] = "mprotect";
    syscall_names[11] = "munmap";
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Использование: %s <путь/к/программе>\n", argv[0]);
        exit(1);
    }

    init_syscall_names();

    pid_t child = fork();
    if (child == 0) {
        // Дочерний процесс
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        raise(SIGSTOP);  // Ждём, пока родитель приконнектится
        execv(argv[1], &argv[1]); 
        perror("execv"); 
        exit(1);
    } else {
        int status;
        struct user_regs_struct regs;
        int entering = 1;

        waitpid(child, &status, 0); // Ожидаем SIGSTOP
        ptrace(PTRACE_SYSCALL, child, NULL, NULL);

        while (1) {
            waitpid(child, &status, 0);
            if (WIFEXITED(status)) break;

            ptrace(PTRACE_GETREGS, child, NULL, &regs);

            if (entering) {
                unsigned long syscall_num = regs.orig_rax;
                const char *name = syscall_num < MAX_SYSCALL && syscall_names[syscall_num]
                                   ? syscall_names[syscall_num]
                                   : "unknown";

                printf("Syscall %-20s (%3llu) | args: 0x%llx, 0x%llx, 0x%llx\n",
                       name, regs.orig_rax, regs.rdi, regs.rsi, regs.rdx);
            } else {
                printf("↳ result = 0x%llx\n", regs.rax);
            }

            entering = 1 - entering;  // Переключаемся между до/после
            ptrace(PTRACE_SYSCALL, child, NULL, NULL);
        }

        printf("Процесс завершился.\n");
    }

    return 0;
}