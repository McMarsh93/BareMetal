/******************************************************************************
 * @file     mem_alloc.c
 * @brief    Memory allocator for Embedded systems (100KB RAM)
 * @version  1.0
 * @date     13 August 2025
 ******************************************************************************/

#include <stdint.h>
#include <stddef.h>

#define RAM_POOL_SIZE       (102400U)     // 100KB memory pool
#define ALIGNMENT           (8U)          // 8-byte alignment
#define BLOCK_HEADER_SIZE   (sizeof(BlockHeader))


/*************************Block Header Structure*******************************/

typedef struct BlockHeader {
    uint32_t block_size;                 // Total size including header
    uint8_t  free;                       // flag--> 1 = free, 0 = allocated
    struct BlockHeader *next;            // Pointer to next block
} BlockHeader;


/***************************Static Memory Pool*********************************/

static uint8_t ram_pool[RAM_POOL_SIZE];
static BlockHeader *free_head = NULL;


/***************************Align size to 8-byte boundary*********************/

static uint32_t align_size(uint32_t size) {
    return (size + (ALIGNMENT - 1U)) & ~(ALIGNMENT - 1U);
}

/***************************Initialize memory pool****************************/

static void init_allocator(void) {
    free_head = (BlockHeader *)ram_pool;
    free_head->block_size = RAM_POOL_SIZE;
    free_head->free = 1;
    free_head->next = NULL;
}

/****************************Allocate memory from pool************************/

void *allocate(int32_t size){
    if (size <= 0 || size > (int32_t)(RAM_POOL_SIZE - BLOCK_HEADER_SIZE)) {
        return NULL;
    }

    if (!free_head) {
        init_allocator();
    }

    uint32_t req_size = align_size((uint32_t)size);
    uint32_t total_size = req_size + BLOCK_HEADER_SIZE;

    BlockHeader *curr = free_head;
    BlockHeader *prev = NULL;

    while (curr != NULL) {
        if (curr->free && curr->block_size >= total_size) {
            if ((curr->block_size - total_size) >= (BLOCK_HEADER_SIZE + ALIGNMENT)) {
                BlockHeader *split_block = (BlockHeader *)((uint8_t *)curr + total_size);
                split_block->block_size = curr->block_size - total_size;
                split_block->free = 1U;
                split_block->next = curr->next;

                curr->block_size = total_size;
                curr->next = split_block;
            }
            curr->free = 0;
            if (prev != NULL) {
                prev->next = curr->next;
            }
            else {
                free_head = curr->next;
            }
            return (void *)((uint8_t *)curr + BLOCK_HEADER_SIZE);
        }
        prev = curr;
        curr = curr->next;
    }
    return NULL;
}

/****************************Free previously allocated memory***********************/

void deallocate(void *ptr) {
    if (!ptr) {
        return;
    }
    BlockHeader *block = (BlockHeader *)((uint8_t *)ptr - BLOCK_HEADER_SIZE);
    block->free = 1;
    block->next = free_head;
    free_head = block;
}

int main(){
  int * mem[100];
  mem[0] = allocate( 128);
  mem[1] = allocate( 1024);
  mem[2] = allocate( 4096);
  deallocate(mem[1]);
  mem[1] = allocate( 512);
}
