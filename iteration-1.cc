#include "../inc/champsim_crc2.h"
#include <iostream>
#include <cassert>
#include <vector>
#include <algorithm>

#define NUM_CORE 4
#define MAX_LLC_SETS 8192
#define LLC_WAYS 16

#define TRUE 1
#define FALSE 0

// Define a structure to hold metadata for each cache line
struct CacheLine {
    uint32_t lru_position;
    uint32_t frequency;
    uint64_t last_access_time;
};

// Cache metadata
CacheLine cache_metadata[MAX_LLC_SETS][LLC_WAYS];

// Global time counter
uint64_t global_time = 0;

// Initialize replacement state
void InitReplacementState()
{
    std::cout << "Initialize LFU-LRU Hybrid replacement state" << std::endl;

    for (int i = 0; i < MAX_LLC_SETS; i++) {
        for (int j = 0; j < LLC_WAYS; j++) {
            cache_metadata[i][j].lru_position = j;
            cache_metadata[i][j].frequency = 0;
            cache_metadata[i][j].last_access_time = 0;
        }
    }
}

// Find replacement victim
uint32_t GetVictimInSet(uint32_t cpu, uint32_t set, const BLOCK *current_set, uint64_t PC, uint64_t paddr, uint32_t type)
{
    uint32_t victim = 0;
    uint32_t min_frequency = UINT32_MAX;
    uint64_t oldest_time = UINT64_MAX;

    for (int i = 0; i < LLC_WAYS; i++) {
        if (cache_metadata[set][i].frequency < min_frequency) {
            min_frequency = cache_metadata[set][i].frequency;
            oldest_time = cache_metadata[set][i].last_access_time;
            victim = i;
        } else if (cache_metadata[set][i].frequency == min_frequency) {
            if (cache_metadata[set][i].last_access_time < oldest_time) {
                oldest_time = cache_metadata[set][i].last_access_time;
                victim = i;
            }
        }
    }

    return victim;
}

// Update replacement state
void UpdateReplacementState(uint32_t cpu, uint32_t set, uint32_t way, uint64_t paddr, uint64_t PC, uint64_t victim_addr, uint32_t type, uint8_t hit)
{
    global_time++;

    if (hit) {
        cache_metadata[set][way].frequency++;
    } else {
        cache_metadata[set][way].frequency = 1;
    }

    cache_metadata[set][way].last_access_time = global_time;

    // Update LRU positions
    for (uint32_t i = 0; i < LLC_WAYS; i++) {
        if (cache_metadata[set][i].lru_position < cache_metadata[set][way].lru_position) {
            cache_metadata[set][i].lru_position++;
        }
    }
    cache_metadata[set][way].lru_position = 0;
}

// Use this function to print out your own stats on every heartbeat 
void PrintStats_Heartbeat()
{
}

// Use this function to print out your own stats at the end of simulation
void PrintStats()
{
    std::cout << "LFU-LRU Hybrid Policy Stats" << std::endl;
}
