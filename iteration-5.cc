#include "../inc/champsim_crc2.h"
#include <cstdint>

#define NUM_CORE 4
#define MAX_LLC_SETS 8192
#define LLC_WAYS 16

#define SAT_INC(x,max)  (x<max)?x+1:x
#define SAT_DEC(x)      (x>0)?x-1:x

#define TRUE 1
#define FALSE 0

#define RRIP_OVERRIDE_PERC   5

#define maxRRPV 3
uint32_t line_rrpv[MAX_LLC_SETS][LLC_WAYS];
uint32_t is_prefetch[MAX_LLC_SETS][LLC_WAYS];
uint32_t fill_core[MAX_LLC_SETS][LLC_WAYS];

#define NUM_LEADER_SETS   64

uint32_t ship_sample[MAX_LLC_SETS];
uint32_t line_reuse[MAX_LLC_SETS][LLC_WAYS];
uint64_t line_sig[MAX_LLC_SETS][LLC_WAYS];

#define maxSHCTR 7
#define SHCT_SIZE (1<<14)
uint32_t SHCT[NUM_CORE][SHCT_SIZE];

uint64_t insertion_distrib[NUM_TYPES][maxRRPV+1];
uint64_t total_prefetch_downgrades;

void InitReplacementState()
{
    int LLC_SETS = (get_config_number() <= 2) ? 2048 : MAX_LLC_SETS;

    cout << "Initialize Enhanced SRRIP state" << endl;

    for (int i=0; i<MAX_LLC_SETS; i++) {
        for (int j=0; j<LLC_WAYS; j++) {
            line_rrpv[i][j] = maxRRPV;
            line_reuse[i][j] = FALSE;
            is_prefetch[i][j] = FALSE;
            line_sig[i][j] = 0;
        }
    }

    for (int i=0; i<NUM_CORE; i++) {
        for (int j=0; j<SHCT_SIZE; j++) {
            SHCT[i][j] = 2; // Start with a slightly stronger reuse probability
        }
    }

    int leaders=0;

    while(leaders<NUM_LEADER_SETS){
      int randval = rand()%LLC_SETS;
      
      if(ship_sample[randval]==0){
        ship_sample[randval]=1;
        leaders++;
      }
    }
}

uint32_t GetVictimInSet (uint32_t cpu, uint32_t set, const BLOCK *current_set, uint64_t PC, uint64_t paddr, uint32_t type)
{
    while (1)
    {
        for (int i=0; i<LLC_WAYS; i++)
            if (line_rrpv[set][i] == maxRRPV) {
                return i;
            }

        for (int i=0; i<LLC_WAYS; i++)
            line_rrpv[set][i]++;
    }

    assert(0);
    return 0;
}

void UpdateReplacementState (uint32_t cpu, uint32_t set, uint32_t way, uint64_t paddr, uint64_t PC, uint64_t victim_addr, uint32_t type, uint8_t hit)
{
    uint32_t sig = line_sig[set][way];

    if (hit) {
        if (type != WRITEBACK) {
            line_rrpv[set][way] = 0;

            if (is_prefetch[set][way]) {
                line_rrpv[set][way] = maxRRPV - 1;
                is_prefetch[set][way] = FALSE;
                total_prefetch_downgrades++;
            }

            if (ship_sample[set] == 1 && line_reuse[set][way] == 0) {
                uint32_t fill_cpu = fill_core[set][way];
                SHCT[fill_cpu][sig] = SAT_INC(SHCT[fill_cpu][sig], maxSHCTR);
                line_reuse[set][way] = TRUE;
            }
        }
        return;
    }

    uint64_t use_PC = (type == PREFETCH) ? ((PC << 1) + 1) : (PC << 1);
    uint32_t new_sig = use_PC % SHCT_SIZE;

    if (ship_sample[set] == 1) {
        uint32_t fill_cpu = fill_core[set][way];

        if (line_reuse[set][way] == FALSE) {
            SHCT[fill_cpu][sig] = SAT_DEC(SHCT[fill_cpu][sig]);
        } else {
            SHCT[fill_cpu][sig] = SAT_INC(SHCT[fill_cpu][sig], maxSHCTR);
        }

        line_reuse[set][way] = FALSE;
        line_sig[set][way] = new_sig;
        fill_core[set][way] = cpu;
    }

    is_prefetch[set][way] = (type == PREFETCH);

    uint32_t priority_RRPV = maxRRPV - 2;

    if (type == WRITEBACK) {
        line_rrpv[set][way] = maxRRPV;
    } else if (SHCT[cpu][new_sig] == 0) {
        line_rrpv[set][way] = (rand()%100 >= RRIP_OVERRIDE_PERC) ? maxRRPV : priority_RRPV;
    } else if (SHCT[cpu][new_sig] == 7) {
        line_rrpv[set][way] = (type == PREFETCH) ? 1 : 0;
    } else {
        line_rrpv[set][way] = priority_RRPV;
    }

    insertion_distrib[type][line_rrpv[set][way]]++;
}

void PrintStats_Heartbeat()
{
}

string names[] = 
{
    "LOAD", "RFO", "PREF", "WRITEBACK" 
};

void PrintStats()
{
    cout << "Insertion Distribution: " << endl;
    for (uint32_t i=0; i<NUM_TYPES; i++) 
    {
        cout << "\t" << names[i] << " ";
        for (uint32_t v=0; v<maxRRPV+1; v++) 
        {
            cout << insertion_distrib[i][v] << " ";
        }
        cout << endl;
    }

    cout << "Total Prefetch Downgrades: " << total_prefetch_downgrades << endl;
}
