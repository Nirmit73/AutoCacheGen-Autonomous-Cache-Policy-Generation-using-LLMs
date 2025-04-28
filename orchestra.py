#!/path-to-python-env-in-HPC
import subprocess
import os
import random
import sqlite3
import datetime
import json
import openai


root_dir="your-ChampSim-directory-path"
ex_dir=os.path.join(root_dir, "example")
trace=os.path.join(root_dir, "trace", "<trace-filename>")
database_path=os.path.join(root_dir, "orchestrator_memory.db")
json_bin=os.path.join(root_dir, "policy_bin.json")

local_dir=os.path.join(root_dir, "example")  

# OpenAI
openai.api_key=os.getenv("OPENAI_API_KEY", "api_key")  # or paste your key here
openai_model="<model_name>"
sys_msg="You are an expert C++ cache replacement policy designer. Respond ONLY with compilable C++ code."


def setup_db(path=database_path):
    con = sqlite3.conect(path)
    con.execute("""
      CREATE TABLE IF NOT EXISTS runs (
        id               INTEGER PRIMARY KEY AUTOINCREMENT,
        timestamp        TEXT,
        prompt           TEXT,
        code             TEXT,
        total_access     INTEGER, total_hit     INTEGER, total_miss     INTEGER,
        load_access      INTEGER, load_hit      INTEGER, load_miss      INTEGER,
        rfo_access       INTEGER, rfo_hit       INTEGER, rfo_miss       INTEGER,
        prefetch_access  INTEGER, prefetch_hit  INTEGER, prefetch_miss  INTEGER
      )
    """)
    con.commit()
    return con



def insert_rec(con, prompt, code, metrics):
    ts=datetime.datetime.utcnow().isoformat()
    con.execute(
      """
      INSERT INTO runs(
        timestamp, prompt, code,
        total_access, total_hit, total_miss,
        load_access, load_hit, load_miss,
        rfo_access, rfo_hit, rfo_miss,
        prefetch_access, prefetch_hit, prefetch_miss
      ) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)
      """,
      (
        ts, prompt, code,
        metrics["total_access"], metrics["total_hit"], metrics["total_miss"],
        metrics["load_access"],  metrics["load_hit"],  metrics["load_miss"],
        metrics["rfo_access"],   metrics["rfo_hit"],   metrics["rfo_miss"],
        metrics["prefetch_access"], metrics["prefetch_hit"], metrics["prefetch_miss"]
      )
    )
    con.commit()


import re

def get_output(path):
    stats={
      "total_access":0, "total_hit":0, "total_miss":0,
      "load_access":0,  "load_hit":0,  "load_miss":0,
      "rfo_access":0,   "rfo_hit":0,   "rfo_miss":0,
      "prefetch_access":0, "prefetch_hit":0, "prefetch_miss":0
    }

    regexes={
      "total":    re.compile(r"^LLC TOTAL\s+ACCESS:\s+(\d+)\s+HIT:\s+(\d+)\s+MISS:\s+(\d+)"),
      "load":     re.compile(r"^LLC LOAD\s+ACCESS:\s+(\d+)\s+HIT:\s+(\d+)\s+MISS:\s+(\d+)"),
      "rfo":      re.compile(r"^LLC RFO\s+ACCESS:\s+(\d+)\s+HIT:\s+(\d+)\s+MISS:\s+(\d+)"),
      "prefetch": re.compile(r"^LLC PREFETCH\s+ACCESS:\s+(\d+)\s+HIT:\s+(\d+)\s+MISS:\s+(\d+)")
    }

    with open(path) as f:
        for line in f:
            for key, rx in regexes.items():
                m=rx.match(line)
                if m:
                    a, h, mi = map(int, m.groups())
                    stats[f"{key}_access"] = a
                    stats[f"{key}_hit"]    = h
                    stats[f"{key}_miss"]   = mi

    if stats["total_access"]==0:
        raise RuntimeError("Failed to parse LLC TOTAL from sim output")
    return stats

def get_top_runs(con, n=3):
    cur = con.cursor()
    cur.execute(
        "SELECT prompt, code, total_hit FROM runs "
        "ORDER BY total_hit DESC LIMIT ?", (n,)
    )
    return cur.fetchall()


def store_if_best(code, hits):
    try:
        lst = json.load(open(json_bin))
    except FileNotFoundError:
        lst = []
    lst.append({"policy": code, "cache_hits": hits})
    lst.sort(key=lambda x: x["cache_hits"], reverse=True)
    json.dump(lst[:10], open(json_bin, "w"), indent=2)


def read_random_cc(folder, num=1):
    files = [f for f in os.listdir(folder) if f.endswith(".cc")]
    chosen = random.sample(files, min(len(files), num))
    out = ""
    for fn in chosen:
        path = os.path.join(folder, fn)
        with open(path, "r", errors="ignore") as f:
            out += f"\n// from " + fn + "\n" + f.read() + "\n"
    return out


BASELINE_DIR=ex_dir
BASELINE_FILES=["hawekeye_final.cc"] 

def load_baseline_code():
    code=""
    for fname in BASELINE_FILES:
        path=os.path.join(BASELINE_DIR, fname)
        if os.path.exists(path):
            with open(path, "r", errors="ignore") as f:
                snippet = f.read()
            code += f"\n// —— CHAMPION: {fname} ——\n{snippet}\n\n"
    return code


def orchestrate():
    os.chdir(root_dir)               
    con=setup_db()
    code=None

    for iteration in range(5):
        prompt=""
        last_code=code
        print(f"\n=== Iteration {iteration} ===")
        
        tops=get_top_runs(con, n=1)
        if tops:
            prompt+="\n// ==== TOP PAST POLICIES ====\n"
            for p, code, hits in tops:
                prompt+=f"// hits={hits}\n{code}\n"
        prompt+="\n// === One more policy to give you idea === \n"
        prompt+=read_random_cc(local_dir, num=1)
        if last_code:
            prompt+="\n// ==== Last policy you created make it different this time from below ====\n"
            prompt+="{last_code} \n"
    
        
        prompt+="""
// Now write a new ChampSim replacement policy plugin (.cc) with:
//  void InitReplacementState();
//  uint32_t GetVictimInSet(...);
//  void UpdateReplacementState(...);
// Include  "../inc/champsim_crc2.h".
// Don't use variables you assume on your own
// Make sure you write the #include < > calls on the top properly and no errors in compiling the code please 
// Output compilable C++ only.
// Try to create a policy that has high load hit rate 
"""

        # Call OpenAI
        resp=openai.chat.completions.create(
            model=openai_model,
            messages=[
                {"role":"system","content":sys_msg},
                {"role":"user","content":prompt}
            ],
            temperature=0.3
        )
        raw=resp.choices[0].message.content
        lines=raw.splitlines()
        while lines and lines[0].strip().startswith("```"):
            lines.pop(0)
        while lines and lines[-1].strip().startswith("```"):
            lines.pop()
        code=""
        code="\n".join(lines).rstrip() + "\n"
        # Save candidate policy
        cand_filename=f"candidate{iteration+34}.cc"
        cand_path=os.path.join(ex_dir, cand_filename)
        with open(cand_path, "w") as f:
            f.write(code)
        print(f"Generated {cand_filename}")

        # Run the provided script to compile & simulate
        run_sh=os.path.join(ex_dir, "run_candidate.sh")
        print(f"Running: {run_sh} for candidate{iteration+34}")
        subprocess.run(["bash", run_sh, str(iteration+34)], check=True)

        # Parse the correct simulation output file
        sim_out=os.path.join(ex_dir, f"simulation_output{iteration+34}.txt")
        metrics=get_output(sim_out)
        print("Metrics:", metrics)  # now shows all four line‐items

        
        store_if_best(code, metrics["total_hit"])
        insert_rec(con, prompt, code, metrics)
       
        print("Recorded run in JSON & SQLite DB")

if __name__ == "__main__":
    orchestrate()
