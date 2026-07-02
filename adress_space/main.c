#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int global_inited = 10;
int global_uninited;
const int global_const = 100;

void print_addresses() {
    int local = 1;
    static int static_inited = 2;
    static int static_uninited;
    const int const_local = 3;

    printf("local:             %p (%d)\n", (void*)&local, local);
    printf("static inited:     %p (%d)\n", (void*)&static_inited, static_inited);
    printf("static not inited: %p (%d)\n", (void*)&static_uninited, static_uninited);
    printf("const local:       %p (%d)\n", (void*)&const_local, const_local);
    printf("global inited:     %p (%d)\n", (void*)&global_inited, global_inited);
    printf("global not inited: %p (%d)\n", (void*)&global_uninited, global_uninited);
    printf("global const:      %p (%d)\n", (void*)&global_const, global_const);
}

int* return_local_address() {
    int local = 1;
    return &local;
}

void heap_operations() {
    printf("\n== Heap operations ==\n");
    char* buffer = (char*)malloc(100 * sizeof(char));
    if(buffer == NULL){
        printf("Не удалось выделить память!\n");
        exit(1);
    }
    strcpy(buffer, "hello world");
    printf("heap buffer:       %p (%s)\n", (void*)buffer, buffer);
    free(buffer);
    printf("after free:        %p (%s)\n", (void*)buffer, buffer);

    char* buffer2 = (char*)malloc(100 * sizeof(char));
    if(buffer2 == NULL){
        printf("Не удалось выделить память!\n");
        exit(1);
    }
    strcpy(buffer2, "hello again");
    printf("new heap buffer:   %p (%s)\n", (void*)buffer2, buffer2);
    char* mid_ptr = buffer2 + 50;
    free(mid_ptr); 
    printf("after wrong free:  %p (%s)\n", (void*)buffer2, buffer2);
}

void env_demo() {

    char* val = getenv("MY_VAR");
    printf("env before:        %s\n", val);
    setenv("MY_VAR", "modified", 1);
    val = getenv("MY_VAR");
    printf("env after:         %s\n", val);
}

int main() {
    printf("PID: %d\n", getpid());
    print_addresses();

    printf("\n== Returning local address ==\n");
    int* dangling = return_local_address();
    printf("dangling pointer:  %p (%d)\n", (void*)dangling, *dangling);

    //heap_operations();

    printf("\n== Env var demo ==\n");
    env_demo();

    sleep(60);

    return 0;
}
