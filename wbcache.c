#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <math.h>

#define WORD_SIZE 8 //64 bit

// Structure to represent a cache line
typedef struct {
    int valid;    // 1 if the line is valid, 0 if not
    int dirty;    // 1 if the block has been written to (write-back)
    uint64_t tag; // The tag from the address
} CacheLine;

// Cache structure
typedef struct {
    int cache_size;    // Total cache size (in bytes)
    int line_size;     // Cache line size (in bytes)
    int num_lines;     // Number of lines in the cache
    CacheLine *lines;  // Array of cache lines
} Cache;

// Function prototypes
Cache *create_cache(int cache_size, int line_size); //initializeCache
void free_cache(Cache *cache); //freeCache
void cache_access(Cache *cache, uint64_t address, char access_type, char operation); //accessCache
uint64_t extract_tag(uint64_t address, int index_bits); //getTagFromAddress 
int extract_index(uint64_t address, int index_bits); //getIndexFromAddress 
void print_reference(char *line, int is_miss); //printReference

int referenceTotal = 0;
int missCount = 0;
int hitCount = 0;
int readMisses = 0;
int writeMisses = 0;

int main(int argc, char *argv[]) {
    // Parse command-line arguments
    if (argc != 5) {
        printf("Usage: %s -c <cache size in kb> -l <line size in words>\n", argv[0]);
        return 1;
    }

    int cache_size_kb = atoi(argv[2]);
    int line_size_words = atoi(argv[4]);

    // Convert inputs to bytes
    int cache_size = cache_size_kb * 1024; // Convert kilobytes to bytes
    int line_size = line_size_words * WORD_SIZE; // Convert words to bytes

    Cache *cache = create_cache(cache_size, line_size);

    // Read trace from standard input one character at a time
    char line[12];
    int line_index = 0;
    int ch;

    while ((ch = getchar()) != EOF) {
        if (ch == '@') {
            line_index = 0; // Reset line index for a new trace
            line[line_index++] = ch;

            // Read the rest of the trace line
            while ((ch = getchar()) != EOF && ch != '\n' && line_index < sizeof(line) - 1) {
                line[line_index++] = ch;
            }

            line[line_index] = '\0'; // Null-terminate the line

            // Parse the trace
            if (line[1] == 'I' || line[1] == 'D') { // Ensure valid access type
                char access_type = line[1]; // 'I'/'D'
                char operation = line[2];   // 'R'/'W'
                uint64_t address = strtoull(&line[3], NULL, 16);
                cache_access(cache, address, access_type, operation);
            }
        }
    }

    printf("Cache Stats: Hits: %d, Misses: %d\n", hitCount, missCount);
    printf("Read Misses: %d, Write Misses: %d\n", readMisses, writeMisses);
    printf("Total References: %d\n", referenceTotal);
    printf("Cache Size: %d bytes, Line Size: %d bytes\n", cache->cache_size, cache->line_size);

    free_cache(cache);
    return 0;
}

// Function to create and initialize cache
Cache *create_cache(int cache_size, int line_size) {
    Cache *cache = (Cache *)malloc(sizeof(Cache));
    cache->cache_size = cache_size;
    cache->line_size = line_size;
    cache->num_lines = cache_size / line_size;
    cache->lines = (CacheLine *)malloc(cache->num_lines * sizeof(CacheLine));

    for (int i = 0; i < cache->num_lines; i++) {
        cache->lines[i].valid = 0;
        cache->lines[i].dirty = 0;
    }

    return cache;
}

// Function to free cache memory
void free_cache(Cache *cache) {
    free(cache->lines);
    free(cache);
}

// Extract tag from address
uint64_t extract_tag(uint64_t address, int index_bits) {
    return address >> (index_bits + 2);
}

// Extract index from address
int extract_index(uint64_t address, int index_bits) {
    return (address >> 2) & ((1 << index_bits) - 1);
}

// Handle cache access (hit or miss)
void cache_access(Cache *cache, uint64_t address, char access_type, char operation) {
    int index_bits = log(cache->num_lines) / log(2); // log2(num_lines)
    int index = extract_index(address, index_bits);
    uint64_t tag = extract_tag(address, index_bits);

    CacheLine *line = &cache->lines[index];

    // Check if it's a hit
    if (line->valid && line->tag == tag) {
        // Cache hit
        hitCount++;
        referenceTotal++;
    } else {
        // Cache miss
        line->tag = tag;
        line->valid = 1;
        line->dirty = (operation == 'W'); // Set dirty bit if write operation

        if (operation == 'W') {
            writeMisses++;
        } else {
            readMisses++;
        }

        printf("Miss: @%c%c%lx\n", access_type, operation, address);
        missCount++;
        referenceTotal++;
    }
}
