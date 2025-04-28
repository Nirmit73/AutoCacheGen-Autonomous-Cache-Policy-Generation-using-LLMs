#include "../inc/champsim_crc2.h"
#include <iostream>
#include <cassert>
#include <unordered_map>
#include <vector>

#define NUM_CORE 4
#define MAX_LLC_SETS 8192
#define LLC_WAYS 16

#define maxRRPV 3
uint32_t rrpv[MAX_LLC_SETS][LLC_WAYS];

// LFU tracking
std::unordered_map<uint64_t, uint32_t> access_counter[MAX_LLC_SETS];

// initialize replacement state
void InitReplacementState()
{
    std::cout << "Initialize Hybrid SRRIP-LFU state" << std::endl;

    for (int i = 0; i < MAX_LLC_SETS; i++) {
        for (int j = 0; j < LLC_WAYS; j++) {
            rrpv[i][j] = maxRRPV;
        }
        access_counter[i].clear();
    }
}

// find replacement victim
// return value should be 0 ~ 15 or 16 (bypass)
uint32_t GetVictimInSet(uint32_t cpu, uint32_t set, const BLOCK *current_set, uint64_t PC, uint64_t paddr, uint32_t type)
{
    // First try to find a line with max RRPV
    for (int i = 0; i < LLC_WAYS; i++) {
        if (rrpv[set][i] == maxRRPV) {
            return i;
        }
    }

    // If no line has max RRPV, use LFU to find the least frequently used line
    uint32_t min_access = UINT32_MAX;
    uint32_t victim_way = 0;
    for (int i = 0; i < LLC_WAYS; i++) {
        uint64_t line_addr = current_set[i].tag;
        if (access_counter[set][line_addr] < min_access) {
            min_access = access_counter[set][line_addr];
            victim_way = i;
        }
    }

    return victim_way;
}

// called on every cache hit and cache fill
void UpdateReplacementState(uint32_t cpu, uint32_t set, uint32_t way, uint64_t paddr, uint64_t PC, uint64_t victim_addr, uint32_t type, uint8_t hit)
{
    uint64_t line_addr = paddr >> 6; // Assuming block size of 64 bytes

    if (hit) {
        rrpv[set][way] = 0;
        access_counter[set][line_addr]++;
    } else {
        rrpv[set][way] = maxRRPV - 1;
        access_counter[set][line_addr] = 1;
    }
}

// use this function to print out your own stats on every heartbeat 
void PrintStats_Heartbeat()
{
    // Implement if needed
}

// use this function to print out your own stats at the end of simulation
void PrintStats()
{
    // Implement if needed
}
