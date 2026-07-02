#define _GNU_SOURCE 
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <signal.h>

#define BUFF_SIZE 4096
#define COUNTER  200000
 
void sigsegv_handler(int signum) {
    printf("Пойман SIGSEGV (код сигнала: %d)!\n", signum);
    sleep(4);
    exit(1);
}

void fill(int i){
    if (i == 0){
        return;
    }
    char buffer[BUFF_SIZE];
    memset(buffer, 0, BUFF_SIZE);
    //usleep(700);
    fill(--i);
}
void fill_stack(int size){
     printf("Выделение памяти на стеке\n");
    fill(size);
}

void fill_heap(){
    printf("Выделение памяти на куче\n");
    char** pointers = (char**)malloc(sizeof(char*) * COUNTER);
    for(int i = 0; i < COUNTER; i++){
        char* buffer = (char*)malloc(sizeof(char) * BUFF_SIZE);
        if(buffer == NULL){
            perror("malloc failed");
            exit(1);
        }
        pointers[i] = buffer;
        memset(buffer, 0, BUFF_SIZE);
        usleep(200);
    }

    sleep(4);
    printf("Освобождение памяти выделенной на куче\n");
    for(int i = 0; i < COUNTER; i++){
        free(pointers[i]);
    }
    free(pointers);
}

void new_mapping(){
    printf("Присоединение нового региона\n");

     void *addr = mmap(NULL, 20 * BUFF_SIZE, PROT_READ | 
        PROT_WRITE,MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (addr == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    char* buffer = (char*)addr;
    for(int i = 0; i < 20; i++){
        memset(buffer + i * BUFF_SIZE, 'a', BUFF_SIZE);
        printf("%d\n", buffer[i*BUFF_SIZE]);
        printf("Заполнена страница %d\n", i);
        usleep(700);
    }
    sleep(10);
    if(munmap(addr, 20 * BUFF_SIZE) == -1){
        perror("munmap failed");
        exit(1);
    }
}


void new_mapping_only_read(){
    printf("Присоединение нового региона\n");

     void *addr = mmap(NULL, 20 * BUFF_SIZE, PROT_READ ,MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (addr == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    char* buffer = (char*)addr;
    for(int i = 0; i < 20; i++){
        memset(buffer + i * BUFF_SIZE, 'a', BUFF_SIZE);
        printf("%d\n", buffer[i*BUFF_SIZE]);
        printf("Заполнена страница %d\n", i);
        usleep(700);
    }

    sleep(6);

   /* if (mprotect(addr, BUFF_SIZE * 20, PROT_READ) == -1) {
        perror("mprotect");
        munmap(addr, BUFF_SIZE*20);
        exit(1);
    }*/

    printf("Права доступа изменены на PROT_READ\n");
    sleep(6);

    memset(addr, 'B', 20*BUFF_SIZE);

    if(munmap(addr, 20 * BUFF_SIZE) == -1){
        perror("munmap failed");
        exit(1);
    }
}

void new_mapping_only_write(){
    printf("Присоединение нового региона\n");

     void *addr = mmap(NULL, 20 * BUFF_SIZE, PROT_READ | 
        PROT_WRITE,MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (addr == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    char* buffer = (char*)addr;
    for(int i = 0; i < 20; i++){
        memset(buffer + i * BUFF_SIZE, 'a', BUFF_SIZE);
        printf("%d\n", buffer[i*BUFF_SIZE]);
        printf("Заполнена страница %d\n", i);
        usleep(700);
    }

    if (mprotect(addr, BUFF_SIZE * 20, PROT_WRITE) == -1) {
        perror("mprotect");
        munmap(addr, BUFF_SIZE*20);
        exit(1);
    }

    printf("Права доступа изменены на PROT_WRITE\n");
    sleep(5);
    printf("buffer[0] = %d\n", buffer[0]);

    sleep(5);

    if(munmap(addr, 20 * BUFF_SIZE) == -1){
        perror("munmap failed");
        exit(1);
    }
}

void new_mapping_separation(){
    printf("Присоединение нового региона\n");

     void *addr = mmap(NULL, 20 * BUFF_SIZE, PROT_READ | 
        PROT_WRITE,MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (addr == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    char* buffer = (char*)addr;
    for(int i = 0; i < 20; i++){
        memset(buffer + i * BUFF_SIZE, 'a', BUFF_SIZE);
        printf("%d\n", buffer[i*BUFF_SIZE]);
        printf("Заполнена страница %d\n", i);
        usleep(700);
    }

    sleep(5);

     if (munmap(addr + 3 * BUFF_SIZE, 3 * BUFF_SIZE) == -1) {
        perror("munmap failed");
        exit(1);
    }

    printf("4 -6 страницы отсоеденены\n");
    sleep(6);

    printf("buffer[BUFF_SIZE*3 + 1] = %d\n", buffer[BUFF_SIZE * 3 +1]);

    if(munmap(addr, 3 * BUFF_SIZE) == -1){
        perror("munmap failed");
        exit(1);
    }
    if(munmap(addr + BUFF_SIZE * 6, 14 * BUFF_SIZE) == -1){
        perror("munmap failed");
        exit(1);
    }
}


int main(){

    signal(SIGSEGV, sigsegv_handler);
    printf("pid:%d\n", getpid());
    sleep(14);
    //fill_stack(2000); // >=2300 стек переполняется
    fill_heap();
    //new_mapping();
    //new_mapping_only_read();
   // new_mapping_only_write();
    //new_mapping_separation();
    //sleep(15);
    return 0;
}