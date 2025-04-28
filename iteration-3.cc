#include "../inc/champsim_crc2.h"
#include <iostream>
#include <vector>
#include <cassert>
#include <unordered_map>

#define NUM_CORE 1
#define LLC_SETS NUM_CORE*2048
#define LLC_WAYS 16

#define maxRRPV 3
uint32_t rrpv[LLC_SETS][LLC_WAYS];
std::unordered_map<uint64_t, uint32_t> pc_access_count;
std::unordered_map<uint64_t, uint32_t> pc_load_count;

// Initialize replacement state
void InitReplacementState()
{
    std::cout << "Initialize Load-Aware SRRIP replacement state" << std::endl;

    for (int i = 0; i < LLC_SETS; i++) {
        for (int j = 0; j < LLC_WAYS; j++) {
            rrpv[i][j] = maxRRPV; // Initialize all lines to the maximum RRPV
        }
    }
}

// Find replacement victim
// Return value should be 0 ~ 15 or 16 (bypass)
uint32_t GetVictimInSet(uint32_t cpu, uint32_t set, const BLOCK *current_set, uint64_t PC, uint64_t paddr, uint32_t type)
{
    // Look for a line with the maximum RRPV
    while (1) {
        for (int i = 0; i < LLC_WAYS; i++) {
            if (rrpv[set][i] == maxRRPV) {
                return i;
            }
        }

        // Increment all RRPVs if no line has the maximum RRPV
        for (int i = 0; i < LLC_WAYS; i++) {
            rrpv[set][i]++;
        }
    }

    // We should not reach here
    assert(0);
    return 0;
}

// Called on every cache hit and cache fill
void UpdateReplacementState(uint32_t cpu, uint32_t set, uint32_t way, uint64_t paddr, uint64_t PC, uint64_t victim_addr, uint32_t type, uint8_t hit)
{
    if (hit) {
        // On a hit, set the RRPV to 0 (most recently used)
        rrpv[set][way] = 0;
    } else {
        // On a miss, adjust RRPV based on PC access frequency and load type
        uint32_t access_count = pc_access_count[PC];
        uint32_t load_count = pc_load_count[PC];

        if (type == LOAD) {
            load_count++;
            pc_load_count[PC] = load_count;
        }

        if (load_count > 10) {
            rrpv[set][way] = maxRRPV - 3; // Frequently accessed loads, strongly favor caching
        } else if (access_count > 20) {
            rrpv[set][way] = maxRRPV - 2; // More frequently accessed, favor caching
        } else {
            rrpv[set][way] = maxRRPV - 1; // Less frequently accessed
        }
    }

    // Update access count for the PC
    pc_access_count[PC]++;
}

// Use this function to print out your own stats on every heartbeat 
void PrintStats_Heartbeat()
{
    // Custom stats can be printed here
}

// Use this function to print out your own stats at the end of simulation
void PrintStats()
{
    // Custom stats can be printed here
}
