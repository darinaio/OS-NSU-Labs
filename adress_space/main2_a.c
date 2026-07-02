#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int main(int argc, char* argv[]){
    
    printf("pid:%d\n", getpid());
    sleep(1);
    execv(argv[0], argv); 
    printf("Hello world!");

    return 0;
}