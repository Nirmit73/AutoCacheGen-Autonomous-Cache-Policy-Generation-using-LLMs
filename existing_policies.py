#!/path-to-python-env-in-HPC
import subprocess
import os
import sqlite3
import datetime
import re

# CONFIG
root_dir="your-ChampSim-directory-path"
ex_dir=os.path.join(root_dir, "example")
database_path=os.path.join(root_dir, "orchestrator_memory.db")

# List of .cc files you want to add
cand_files=["lime.cc","hawkeye_final.cc","red.cc","ship++.cc","dancrc2.cc","leeway.cc"]

def setup_db(path=database_path):
    con=sqlite3.conect(path)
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
        metrics["load_access"], metrics["load_hit"], metrics["load_miss"],
        metrics["rfo_access"],  metrics["rfo_hit"],  metrics["rfo_miss"],
        metrics["prefetch_access"], metrics["prefetch_hit"], metrics["prefetch_miss"]
      )
    )
    con.commit()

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

def main():
    os.chdir(ex_dir)
    con=setup_db()

    for fname in cand_files:
        base=fname.replace(".cc", "")
        print(f"\nProcessing {fname}...")

        compile_cmd = f"g++ -Wall --std=c++11 -o {base} {fname} ../lib/config1.a"
        subprocess.run(compile_cmd, shell=True, check=True)

        sim_out_file = f"simulation_output_{base}.txt"
        run_cmd=f"./{base} -warmup_instructions 1000000 -simulation_instructions 10000000 -traces /share/csc591s25/vbpatel3/ChampSim_CRC2/trace/mcf_250B.trace.gz > {sim_out_file}"
        subprocess.run(run_cmd, shell=True, check=True)

        metrics=get_output(sim_out_file)

        with open(fname, "r", errors="ignore") as f:
            code_content = f.read()

        insert_rec(con, prompt=f"Manual import of {fname}", code=code_content, metrics=metrics)
        print(f"Stored {fname} in DB.")

if __name__ == "__main__":
    main()
