#include "common_includes.h"

void swap(void *a, void *b){
    void *tmp = a;
    a = b;
    b = tmp;
}