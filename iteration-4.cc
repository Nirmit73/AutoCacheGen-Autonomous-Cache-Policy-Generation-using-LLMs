#include "../inc/champsim_crc2.h"
#include <vector>
#include <cstdint>
#include <cassert>
#include <iostream>
#include <unordered_map>

#define NUM_CORE 4
#define LLC_SETS NUM_CORE*2048
#define LLC_WAYS 16
#define maxRRPV 3

uint32_t rrpv[LLC_SETS][LLC_WAYS];
std::unordered_map<uint64_t, uint32_t> PC_reuse_counter;

// Initialize replacement state
void InitReplacementState()
{
    for (int i = 0; i < LLC_SETS; i++) {
        for (int j = 0; j < LLC_WAYS; j++) {
            rrpv[i][j] = maxRRPV;
        }
    }
}

// Find replacement victim
// Return value should be 0 ~ 15 or 16 (bypass)
uint32_t GetVictimInSet(uint32_t cpu, uint32_t set, const BLOCK *current_set, uint64_t PC, uint64_t paddr, uint32_t type)
{
    // SRRIP, look for the maxRRPV line
    while (1) {
        for (int i = 0; i < LLC_WAYS; i++) {
            if (rrpv[set][i] == maxRRPV) {
                return i;
            }
        }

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
    // Do not update when bypassing
    if (way == LLC_WAYS) return;

    // Write-backs do not change rrpv
    if (type == WRITEBACK) return;

    // Update reuse counter for the PC
    if (hit) {
        PC_reuse_counter[PC]++;
        rrpv[set][way] = 0;
    } else {
        if (PC_reuse_counter[PC] > 2) {
            rrpv[set][way] = 0; // High reuse, prioritize this line
        } else {
            rrpv[set][way] = maxRRPV - 1;
        }
    }
}

// Use this function to print out your own stats on every heartbeat 
void PrintStats_Heartbeat()
{
    // Implement your heartbeat stats here
}

// Use this function to print out your own stats at the end of simulation
void PrintStats()
{
    // Implement your end of simulation stats here
    std::cout << "PC Reuse Counter Statistics:" << std::endl;
    for (const auto& entry : PC_reuse_counter) {
        std::cout << "PC: " << entry.first << " Reuse Count: " << entry.second << std::endl;
    }
}
