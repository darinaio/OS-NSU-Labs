#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h> 


static ssize_t my_write(int fd, const void *buf, size_t count){
    return syscall(SYS_write, fd, buf, count);
}
int main(){
    my_write(1, "Hello world!\n", 13);
    return 0;
}