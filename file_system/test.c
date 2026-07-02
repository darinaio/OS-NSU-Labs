#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#define BUFF_SIZE (1024 * 4) 
#define COUNTER 50


int main() {
    printf("PID:%d\n", getpid());
    sleep(10);
    printf("Выделение памяти на куче\n");
    char** pointers = (char**)malloc(sizeof(char*) * COUNTER);
    sleep(2);
    for(int i = 0; i < COUNTER; i++){
        char* buffer = (char*)malloc(sizeof(char) * BUFF_SIZE);
        if(buffer == NULL){
            perror("malloc failed");
            exit(1);
        }
        pointers[i] = buffer;
        memset(buffer, 10, BUFF_SIZE);
        sleep(2);
    }

    printf("Освобождение памяти выделенной на куче\n");
    for(int i = 0; i < COUNTER; i++){
        free(pointers[i]);
        sleep(1);
    }
    free(pointers);
    sleep(15);
    return 0;
}