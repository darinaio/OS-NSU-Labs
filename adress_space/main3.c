#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>

#define HEAP_SIZE (1024 * 4)  //одна страница
#define IS_FREE 1
#define IS_ALLOCATED 0

typedef struct Chank {
    size_t size;              // Размер блока данных
    short status;             // Статус (занят/свободен)
    struct Chank* next_addr;  // Указатель на следующий блок
    struct Chank* pred_addr;  // Указатель на предыдущий блок
    char debug;               // Флаг для отладки 
} Chank;

void* heap_addr;  
Chank* head;   

void init() {
    const char *filename = "my_heap";

    int fd = open(filename, O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd == -1) {
        perror("open");
        exit(1);
    }

    if (ftruncate(fd, HEAP_SIZE) == -1) {
        perror("ftruncate");
        exit(1);
    }

    heap_addr = mmap(NULL, HEAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (heap_addr == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    printf("HEAP_ADDR = %p\n", heap_addr);

    if (close(fd) == -1) {
        perror("close failed");
    }

    Chank chank = {
        .size = HEAP_SIZE - sizeof(Chank),  
        .status = IS_FREE,
        .next_addr = NULL,
        .pred_addr = NULL,
        .debug = 'F'
    };

    memcpy(heap_addr, &chank, sizeof(Chank));
    head = (Chank*)heap_addr;
}


void* my_malloc(size_t size){
    if(size ==0){
        return NULL;
    }
    if(size > HEAP_SIZE){
        errno = EINVAL;
        return NULL;
    }
    size = (size + 7) & ~7;
    void* return_ptr = NULL;
    Chank* current_ptr = head;
    while(1){
          if(current_ptr == NULL){
            errno = EINVAL;
            return NULL;
        }
       // printf("current_ptr = %p\n", current_ptr);
        if(current_ptr->status == IS_ALLOCATED ||
             (current_ptr->size - size - sizeof(Chank) < 0)){
            current_ptr = current_ptr->next_addr;
            continue;
        }
        current_ptr->status = IS_ALLOCATED;
        current_ptr->debug = 'A';
        return_ptr = (void*)current_ptr + sizeof(Chank);
        if(current_ptr->size - size - sizeof(Chank) * 2 - 8 > 0) {
            size_t new_size = current_ptr->size - size;
            Chank chank = {
                .size = new_size - sizeof(Chank),
                .status = IS_FREE,
                .next_addr = current_ptr->next_addr,
                .pred_addr = current_ptr,
                .debug = 'F'
            };
            
            // Вычисляем адрес нового чанка правильно
            void* new_chunk_addr = (char*)current_ptr + sizeof(Chank) + size;
            memcpy(new_chunk_addr, &chank, sizeof(Chank));
            
            // Устанавливаем указатели правильно
            current_ptr->next_addr = (Chank*)new_chunk_addr;
            current_ptr->size = size;
            
            return return_ptr;
        }
    }
}

void my_free(void* ptr) {
    if (ptr == NULL) {
        return;
    }
    if ((char*)ptr < (char*)heap_addr || (char*)ptr >= (char*)heap_addr + HEAP_SIZE) {
        printf("Error: trying to free pointer not from my_heap:%p\n", ptr);
        return;
    }

    Chank* chunk_to_free = (Chank*)((char*)ptr - sizeof(Chank));
    Chank* next = (Chank*)chunk_to_free->next_addr;
    Chank* pred = (Chank*)chunk_to_free->pred_addr;

    if (next != NULL && ((char*)next < (char*)heap_addr || (char*)next >= (char*)heap_addr + HEAP_SIZE)) {
        printf("Error: invalid pointer:%p\n", ptr);
        return;
    }

    if (pred != NULL && ((char*)pred < (char*)heap_addr || (char*)pred >= (char*)heap_addr + HEAP_SIZE)){
        printf("Error: invalid pointer:%p\n", ptr);
        return;
    }

    if(pred != NULL && pred->next_addr != chunk_to_free){
        printf("Error: invalid pointer:%p\n", ptr);
        return;
    }
    if(next!= NULL && next->pred_addr != chunk_to_free){
         printf("Error: invalid pointer:%p\n", ptr);
        return;
    }

    if (chunk_to_free->status != IS_ALLOCATED) {
        printf("Error: trying to free already freed ptr:%p\n", ptr);
        return;
    }


    chunk_to_free->status = IS_FREE;
    chunk_to_free->debug = 'F';

    // Пытаемся объединить с последующим свободным блоком
    if (chunk_to_free->next_addr != NULL && chunk_to_free->next_addr->status == IS_FREE) {
        chunk_to_free->size += sizeof(Chank) + chunk_to_free->next_addr->size;
        chunk_to_free->next_addr = chunk_to_free->next_addr->next_addr;
        if (chunk_to_free->next_addr != NULL) {
            chunk_to_free->next_addr->pred_addr = chunk_to_free;
        }
    }

    // Пытаемся объединить с предыдущим свободным блоком
    if (chunk_to_free->pred_addr != NULL && chunk_to_free->pred_addr->status == IS_FREE) {
        chunk_to_free->pred_addr->size += sizeof(Chank) + chunk_to_free->size;
        chunk_to_free->pred_addr->next_addr = chunk_to_free->next_addr;
        if (chunk_to_free->next_addr != NULL) {
            chunk_to_free->next_addr->pred_addr = chunk_to_free->pred_addr;
        }
        chunk_to_free = chunk_to_free->pred_addr;
    }

    // Если это первый свободный блок, делаем его головным
    if (chunk_to_free->pred_addr == NULL) {
        head = chunk_to_free;
    }
}
int main() {
    init();

   /*char* buffer = (char*)my_malloc(100 * sizeof(char));
    memset(buffer, 10, 100);
    my_free(buffer + 50);*/

   sleep(2);

    char** pointers = (char**)my_malloc(sizeof(char*) * 5);
    if (pointers == NULL){
        perror("my_malloc failed");
        if (munmap(heap_addr, HEAP_SIZE) == -1) {
            perror("munmap failed");
            exit(1);
        }
    }

    for(int i = 0; i < 5; i++){
        pointers[i] = (char*)my_malloc(sizeof(char) * 50);
        if (pointers[i] == NULL){
            perror("my_malloc failed");
            if (munmap(heap_addr, HEAP_SIZE) == -1) {
                perror("munmap failed");
            }
            exit(1);
        }
        sleep(2);
        memset(pointers[i], 65, 50);
        sleep(2);
    }

    sleep(2);
    for(int i = 0; i < 5; i++){
        my_free(pointers[i]);
        sleep(2);
    }

    my_free(pointers);
    sleep(2);
    
    if (munmap(heap_addr, HEAP_SIZE) == -1) {
        perror("munmap failed");
    }

    return 0;
}