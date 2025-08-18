#include "dogfault.h"
#include "cache.h"
#include <assert.h>
#include <ctype.h>
#include <getopt.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include "config.h"

// HELPER FUNCTIONS USEFUL FOR IMPLEMENTING THE CACHE

// DO NOT MODIFY THIS FILE. INVOKE AFTER EACH ACCESS FROM runTrace
void print_result(result r) {
  if (r.status == CACHE_EVICT)
    printf(" [status: miss eviction, victim_block: 0x%llx, insert_block: 0x%llx]",
           r.victim_block_addr, r.insert_block_addr);
  if (r.status == CACHE_HIT)
    printf(" [status: hit]");
  if (r.status == CACHE_MISS)
    printf(" [status: miss, insert_block: 0x%llx]", r.insert_block_addr);
}

/* This is the entry point to operate the cache for a given address in the trace file.
 * First, is increments the global lru_clock in the corresponding cache set for the address.
 * Second, it checks if the address is already in the cache using the "probe_cache" function.
 * If yes, it is a cache hit:
 *     1) call the "hit_cacheline" function to update the counters inside the hit cache 
 *        line, including its lru_clock and access_counter.
 *     2) record a hit status in the return "result" struct and update hit_count 
 * Otherwise, it is a cache miss:
 *     1) call the "insert_cacheline" function, trying to find an empty cache line in the
 *        cache set and insert the address into the empty line. 
 *     2) if the "insert_cacheline" function returns true, record a miss status and the
          inserted block address in the return "result" struct and update miss_count
 *     3) otherwise, if the "insert_cacheline" function returns false:
 *          a) call the "victim_cacheline" function to figure which victim cache line to 
 *             replace based on the cache replacement policy (LRU and LFU).
 *          b) call the "replace_cacheline" function to replace the victim cache line with
 *             the new cache line to insert.
 *          c) record an eviction status, the victim block address, and the inserted block
 *             address in the return "result" struct. Update miss_count and eviction_count.
 */
result operateCache(const unsigned long long address, Cache *cache) {
    result r;

    // Part 1: Find the set index and increment the global LRU clock
    unsigned long long set_index = cache_set(address, cache);
    Set *target_set = &cache->sets[set_index];
    target_set->lru_clock++;

    // Part 2: Check if it's a hit
    if (probe_cache(address, cache)) {
        hit_cacheline(address, cache);  // update LRU or LFU info
        r.status = CACHE_HIT;
        r.victim_block_addr = 0;
        r.insert_block_addr = 0;
        cache->hit_count++;
        return r;
    }

    // Part 3: Miss — Try to insert into an empty line
    bool inserted = insert_cacheline(address, cache);
    if (inserted) {
        r.status = CACHE_MISS;
        r.victim_block_addr = 0;
        r.insert_block_addr = address_to_block(address, cache);
        cache->miss_count++;
        return r;
    }

    // Part 4: Eviction — No empty line, need to evict a victim
    unsigned long long victim_addr = victim_cacheline(address, cache);
    replace_cacheline(victim_addr, address, cache);
    
    r.status = CACHE_EVICT;
    r.victim_block_addr = victim_addr;
    r.insert_block_addr = address_to_block(address, cache);
    cache->miss_count++;
    cache->eviction_count++;
    return r;
}


// HELPER FUNCTIONS USEFUL FOR IMPLEMENTING THE CACHE
// Given an address, return the block (aligned) address,
// i.e., byte offset bits are cleared to 0
unsigned long long address_to_block(const unsigned long long address,
                                const Cache *cache) {
return((address>>cache->blockBits)<<cache->blockBits);
}

// Return the cache tag of an address
unsigned long long cache_tag(const unsigned long long address,
                             const Cache *cache) {
  /* YOUR CODE HERE */
  return address >>((cache->setBits)+(cache->blockBits));
}

// Return the cache set index of the address
unsigned long long cache_set(const unsigned long long address,
                             const Cache *cache) {
  /* YOUR CODE HERE */

  unsigned long long address_shifted = address>>(cache->blockBits);
  int mask = (1ULL<<(cache->setBits))-1;
  return address_shifted & mask;
}

// Check if the address is found in the cache. If so, return true. else return false.
bool probe_cache(const unsigned long long address, const Cache *cache) {
  /* YOUR CODE HERE */
  unsigned long long tag_address = cache_tag(address,cache);
  unsigned long long set_index = cache_set(address,cache);
  Set* target = &cache->sets[set_index];

  for(int i = 0; i<(cache->linesPerSet); ++i){
    Line* line = &target->lines[i];

    if((line->valid==1)&& line->tag == tag_address){
      return true;
    }


  }
 return false;
}

// Access address in cache. Called only if probe is successful.
// Update the LRU (least recently used) or LFU (least frequently used) counters.
void hit_cacheline(const unsigned long long address, Cache *cache){
  /* YOUR CODE HERE */
  unsigned long long tag_address = cache_tag(address,cache);
  unsigned long long set_index = cache_set(address,cache);
  Set* target = &cache->sets[set_index];

  for(int i = 0; i<(cache->linesPerSet); ++i){
    Line* line = &target->lines[i];

    if((line->valid==1)&& line->tag == tag_address){
      line->lru_clock = target->lru_clock;
      target->lru_clock +=1;

      if(cache->lfu == 1){
        line->access_counter +=1;
      }
      break;
    }


  }
 }

/* This function is only called if probe_cache returns false, i.e., the address is
 * not in the cache. In this function, it will try to find an empty (i.e., invalid)
 * cache line for the address to insert. 
 * If it found an empty one:
 *     1) it inserts the address into that cache line (marking it valid).
 *     2) it updates the cache line's lru_clock based on the global lru_clock 
 *        in the cache set and initiates the cache line's access_counter.
 *     3) it returns true.
 * Otherwise, it returns false.  
 */ 
bool insert_cacheline(const unsigned long long address, Cache *cache) {
  /* YOUR CODE HERE */
  unsigned long long block_address = address_to_block(address,cache);
  unsigned long long tag_address = cache_tag(address,cache);
  unsigned long long set_index = cache_set(address,cache);
   Set* target = &cache->sets[set_index];
for(int i = 0; i<(cache->linesPerSet); ++i){
    Line* line = &target->lines[i];

    if(line->valid == false){
      line->tag = tag_address;
      line->block_addr = block_address;
      line->valid = true;
      line->lru_clock = target->lru_clock;
      target->lru_clock +=1;
      line->access_counter = 0;
      return true;
    }
  }
  
   return false;
}

// If there is no empty cacheline, this method figures out which cacheline to replace
// depending on the cache replacement policy (LRU and LFU). It returns the block address
// of the victim cacheline; note we no longer have access to the full address of the victim
unsigned long long victim_cacheline(const unsigned long long address,
                                const Cache *cache) {
  /* YOUR CODE HERE */
   unsigned long long set_index = cache_set(address,cache);
   int victim_index = 0;
   Set* target = &cache->sets[set_index];
for(int i = 0; i<(cache->linesPerSet); ++i){
    Line* line = &target->lines[i];
    Line* victim_line = &target -> lines [victim_index];


    if(cache->lfu == 0){

      if (line->lru_clock<victim_line->lru_clock){
        victim_index = i;
      }
     
    }else { // using LFU method

      if(line->access_counter < victim_line -> access_counter){
        victim_index = i;
      } else if((line->access_counter == victim_line->access_counter) && (line->lru_clock < victim_line->lru_clock)){
        victim_index = i;
      }
    }


  }
  return (target->lines[victim_index].block_addr);
  
}

/* Replace the victim cacheline with the new address to insert. Note for the victim cachline,
 * we only have its block address. For the new address to be inserted, we have its full address.
 * Remember to update the new cache line's lru_clock based on the global lru_clock in the cache
 * set and initiate the cache line's access_counter.
 */
void replace_cacheline(const unsigned long long victim_block_addr,
		       const unsigned long long insert_addr, Cache *cache) {
  /* YOUR CODE HERE */

  unsigned long long address_shifted = victim_block_addr>>(cache->blockBits);
  unsigned long long tag_addr = cache_tag(insert_addr,cache);
  int mask = (1ULL<<(cache->setBits))-1;
  unsigned long long set_index = address_shifted & mask;
  Set* target = &cache->sets[set_index];

  for(int i = 0; i<cache->linesPerSet; ++i){
    Line* line = &target->lines[i];
    if(line->block_addr == victim_block_addr){
      line->block_addr = address_to_block(insert_addr,cache);
      line->valid = true;
      line->tag =  tag_addr;
      line->lru_clock = target->lru_clock;
      line->access_counter = 0;
      break;
    }

  }
  }

// allocate the memory space for the cache with the given cache parameters
// and initialize the cache sets and lines.
// Initialize the cache name to the given name 
void cacheSetUp(Cache *cache, char *name) {
  int num_sets = 1 << cache -> setBits; //get number of sets 2^(number of set  index bits)
  cache->sets = (Set*) malloc(sizeof(Set)* num_sets);//Allocate memory for all sets in Cache
for (int i = 0; i < num_sets; ++i) {
    Set *set = &cache->sets[i];//get a pointer to the current set 
    set-> lines = (Line *) malloc(sizeof(Line) * cache->linesPerSet);
    //Allocate memory for all lines in the set. Each set contains linesPerSet lines (associativity)
    assert(set->lines != NULL);//Check if the allocation was succesful
  for (int j = 0; j < cache->linesPerSet; ++j) {
//Initialize all fields starting values
        Line *line = &set-> lines[j];
        line->lru_clock =0;
        line->tag = 0;
        line->access_counter = 0;
        line->block_addr = 0;
        line->valid = false;
    }
    set->lru_clock = 0;//Initialize global LRU clock
  }
  // Step 6: Initialize global cache statistics counters
  cache->hit_count = 0;
  cache->miss_count = 0;
  cache->eviction_count = 0;

  cache->name = strdup(name);
}


// deallocate the memory space for the cache
void deallocate(Cache *cache) {
  // Calculate the number of sets: 2^setBits
  int num_sets = 1 << cache->setBits;

  // Loop through each cache set
  for (int i = 0; i < num_sets; ++i) {
    Set*set = &cache->sets[i];  // Get a pointer to the i-th set

    // If the set's lines (i.e., array of cache blocks) were allocated, free them
    if (set->lines != NULL) {
      free(set->lines);      // Free memory allocated for cache lines in this set
      set->lines = NULL;     // Set pointer to NULL to avoid dangling pointer
    }
  }

  // After all sets are processed, free the array of sets itself
  if (cache->sets != NULL) {
    free(cache->sets);       // Free memory allocated for all sets
    cache->sets = NULL;      // Set pointer to NULL to avoid dangling pointer
  }

  // Optionally reset cache statistics (not strictly needed, but good practice)
  cache->hit_count = 0;
  cache->miss_count = 0;
  cache->eviction_count = 0;
}

// print out summary stats for the cache
void printSummary(const Cache *cache) {
  printf("%s hits: %d, misses: %d, evictions: %d\n", cache->name, cache->hit_count,
         cache->miss_count, cache->eviction_count);
} 

int processCacheOperation(unsigned long address, Cache *cache) {
    result r;
    /*YOUR CODE HERE*/
    if (r.status == CACHE_HIT) {
        return CACHE_HIT_LATENCY;
    } else if (r.status == CACHE_MISS)
    {
        return CACHE_MISS_LATENCY;
    }
    else
    {
        return CACHE_OTHER_LATENCY;
    }
}
