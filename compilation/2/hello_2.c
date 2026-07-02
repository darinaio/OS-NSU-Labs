#include <stdio.h>
#include "hello_static.h"
int main(){

    printf("Hello from main!\n");
    hello_from_static_lib();  
      
    return 0;
}