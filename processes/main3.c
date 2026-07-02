#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>
#include <stdint.h>

#define STACK_SIZE (1024 * 4) //одна страница

void recursive_hello(int depth) {
    if (depth == 0) return;

    char hello[] = "hello world";
    void *ret_addr = __builtin_return_address(0);

    printf("Depth %d(%p): %s | return address: %p(%p)\n", depth, &depth, hello, ret_addr, &ret_addr);

    recursive_hello(depth - 1);
}

int child_func(void *arg) {
    recursive_hello(10);
    return 0;
}

int main(){
    const char *filename = "stackfile";

    int fd = open(filename, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd == -1) {
        perror("open");
        exit(1);
    }

    if (ftruncate(fd, STACK_SIZE) == -1) { //увеличить 
        perror("ftruncate");
        exit(1);
    }

    void *stack = mmap(NULL, STACK_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (stack == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }

     if(close(fd) == -1){
        perror("close failed");
    }
   
    memset(stack, 0, STACK_SIZE);

    pid_t pid = clone(child_func,(char *)stack + STACK_SIZE, SIGCHLD, NULL); 
    if (pid == -1) {
        perror("clone");
        exit(1);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        exit(1);
    }
    if (WIFEXITED(status)) {
        printf("Child exited normally with code = %d\n", WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        printf("Child was terminated by signal %d\n", WTERMSIG(status));
    } else {
        printf("Child terminated abnormally\n");
    }

    if(munmap(stack, STACK_SIZE) == -1){
        perror("munmap failed");
    }

    return 0;
}