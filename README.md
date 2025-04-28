# AutoCacheGen-Autonomous-Cache-Policy-Generation-using-LLMs

# ChampSim-LLM Orchestrator

## Introduction
This repository contains a Python-driven orchestration framework that uses an LLM (GPT-4o) to automatically generate, compile, and evaluate cache-replacement policies in the ChampSim simulator. At each iteration the system:

1. Retrieves context from baseline champion policies (e.g. **lime.cc**).
2. Appends a random snippet of prior candidate code.
3. Retrieval-Augmented-Generation (RAG) of its own best past policies.
4. Prompts the LLM to emit a new, compilable C++ policy plugin.
5. Compiles & runs the policy under ChampSim.
6. Parses detailed LLC stats (TOTAL, LOAD, RFO, PREFETCH).
7. Computes **total hit rate** and logs everything in both JSON and SQLite.
8. Feeds the best policies back into future prompts, closing the feedback loop.

This end-to-end system demonstrates:

- **LLM + System Tool Integration**  
- **Automated Metric Logging & Feedback**  
- **Persistent Memory (SQLite & JSON)**  
- **Reproducible HPC Deployment**  
- **Iterative Performance Improvement**

---

## Prerequisites

- **HPC environment** (Linux cluster with Bash, Python 3.8+, Git)  
- ChampSim simulator cloned at `/share/csc591s25/<user>/ChampSim_CRC2/`  
- Python packages:
  ```bash
  pip install openai
  ```
- An **OpenAI API key** with permission to call GPT-4o.  

---

## Setup Instructions

1. **Clone this repo** into your HPC home:
   ```bash
   cd <your-directory>
   git clone <Official-ChampSim-repository>
   (For Older version of ChampSim simply run below command on HPC terminal:
    wget https://www.dropbox.com/s/o6ct9p7ekkxaoz4/ChampSim_CRC2_ver2.0.tar.gz)
   ```

2. **Place Champion Policies** (e.g. `lime.cc`, `hawkeye.cc`) under:
   ```
   ChampSim_CRC2/example/baseline_policies/
   ```

3. **Ensure `run_candidate.sh`** exists and is executable in:
   ```
   ChampSim_CRC2/example/run_candidate.sh
   ```

4. **Set your API key** in your environment:
   ```bash
   export OPENAI_API_KEY="sk-…your-key…"
   ```

---

## Running the Orchestrator

From the project root on an HPC login or compute node:

```bash
cd /<your-directory>/ChampSim_CRC2
python3 orchestra.py
```

By default, the script runs **5 iterations**. You’ll see:

- Generated prompts & code dumps to `example/candidate.cc`
- ChampSim outputs to `example/simulation_output.txt`
- Iteration logs in the console
- Cumulative metrics in `policy_bin.json` (top-10)  
- Full history in `orchestrator_memory.db`

---

## Directory Structure

```
ChampSim_CRC2/
├── example/
│   ├── baseline_policies/      # reference .cc files (lime.cc, etc)
│   ├── candidate.cc            # LLM-generated policy
│   ├── run_candidate.sh        # compile & run script
│   └── simulation_output.txt   # ChampSim run log
├── trace/
│   └── astar_313B.trace.gz     # example trace file
├── inc/                        # ChampSim includes
├── lib/                        # ChampSim static libs (config1.a)
├── src/                        # ChampSim source
├── orchestra.py                # main orchestration script
├── orchestrator_memory.db      # SQLite history DB
└── policy_bin.json             # JSON top-10 policies
```

---

## Configuration

At the top of `orchestra.py`, you can adjust:

| Variable            | Description                                      |
|---------------------|--------------------------------------------------|
| `ROOT_DIR`          | ChampSim project root                            |
| `EXAMPLE_DIR`       | Where candidate & baseline .cc files live        |
| `TRACE_FILE`        | Path to your compressed trace                    |
| `DB_PATH`           | Location of the SQLite memory DB                 |
| `JSON_BIN`          | Location of the JSON top-10 file                 |
| `LOCAL_CC_DIR`      | Folder for random snippet injection              |
| `OPENAI_MODEL`      | LLM model name (e.g. `gpt-4o`)                   |
| `SYSTEM_MSG`        | System prompt guiding the LLM’s behavior         |

---

## Workflow Diagram

```
┌─────────────────────────────┐
│ Start orchestra.py         │
└────────────┬────────────────┘
             │
             ▼
┌─────────────────────────────┐
│ init_db() → SQLite table    │
└────────────┬────────────────┘
             │
             ▼
┌─────────────────────────────┐
│ load_baseline_code() on 0   │
└────────────┬────────────────┘
             │
             ▼
┌─────────── Loop (0…4) ──────┐
│ 1) Build prompt             │
│ 2) openai.chat → candidate  │
│ 3) run_candidate.sh         │
│ 4) parse_sim_output()       │
│ 5) compute hit rate         │
│ 6) store_if_best & store_run│
└────────────┬────────────────┘
             │
             ▼
┌─────────────────────────────┐
│ End (logs + DB + JSON)      │
└─────────────────────────────┘
```

---

## Logging & Results

- **Console output** shows each iteration’s metrics.  
- **`policy_bin.json`** keeps your top-10 policies by overall hit rate.  
- **`orchestrator_memory.db`** tracks every run’s prompt, code, detailed LLC stats, and overall hit rate.  
- You can inspect the database file with:
  ```bash
  sqlite3 orchestrator_memory.db
  sqlite> SELECT id, timestamp, overall_hit_rate FROM runs ORDER BY overall_hit_rate DESC;
  ```

---

## Troubleshooting

- **Assertion failures** in ChampSim → refine your system prompt to require **every** code path to return a valid index.  
- **Rate limit errors** → lower `max_tokens` or throttle calls with `time.sleep()`.  
- **KeyErrors in JSON** → use `x.get("overall_hit_rate", 0)` when sorting, or delete `policy_bin.json` to start fresh.  

---

## Contributing

1. Fork the repo  
2. Create a feature branch  
3. Submit a pull request  

Please document any new dependencies or required changes to `run_candidate.sh`.

---

## License

This project is released under the **MIT License**. See [LICENSE](LICENSE) for details.

---

## Acknowledgements

- **ChampSim** authors for the simulator framework  
- **OpenAI** for the LLM API  
- Team Members:  
  Nirmit Patel  
  Vyom Patel  
  Priyanshu Malaviya  
  Ashwini Ramanuj  
  Vaishvi Shah  
