#include "parking.h"
#include <stdio.h>
int run_server(void);
int main(void){
    puts("======================================");
    puts(" PARKSMART PRO - 60 BAY DSA BACKEND");
    puts("======================================");
    load_data();
    printf("Loaded %d active vehicle record(s).\n",active_count());
    puts("Capacity: 3 zones x 20 spaces = 60 total");
    return run_server();
}
