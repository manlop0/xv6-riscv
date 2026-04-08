#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PTE_A (1L << 6)
#define PTE_D (1L << 7)

int global_var = 123;

int main(void) {
    
    int stack_var = 10;
    char *heap_array;
    
    printf("\n=== 1. Page table at start ===\n");
    pgtable_dump();


    heap_array = sbrk(12288); // 3 pages
    printf("\n=== 2. After allocating 3 pages ===\n");
    pgtable_dump();

    pgtable_clear_flags(&global_var, sizeof(global_var), PTE_A | PTE_D);
    pgtable_clear_flags(&stack_var, sizeof(stack_var), PTE_A | PTE_D);
    pgtable_clear_flags(heap_array, 12288, PTE_A | PTE_D);
    
    printf("\n=== 3. After clearing A and D flags ===\n");
    pgtable_dump();

    

    int temp = heap_array[0] + heap_array[8192]; 
    temp += global_var;
    temp += stack_var;
    
    printf("\n=== 4. Waiting flag A after reading data ===\n");
    pgtable_dump();
    printf("Check Heap 'A': %d\n", pgtable_check_flags(heap_array, 12288, PTE_A));
    printf("Check Heap 'D': %d\n", pgtable_check_flags(heap_array, 12288, PTE_D));

    pgtable_clear_flags(heap_array, 12288, PTE_A | PTE_D);



    heap_array[0] = temp;
    heap_array[4096] = temp;
    
    printf("\n=== 5. Waiting for flags A and D after writing data ===\n");
    pgtable_dump();
    printf("Check Heap 'A': %d\n", pgtable_check_flags(heap_array, 12288, PTE_A));
    printf("Check Heap 'D': %d\n", pgtable_check_flags(heap_array, 12288, PTE_D));

    sbrk(-12288);
    printf("\n=== 6. After freeing heap ===\n");
    pgtable_dump();

    exit(0);
}