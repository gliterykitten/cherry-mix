#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Sample one process's CPU and memory use from /proc (no dependencies).

    procstat.py PID SECONDS [LABEL]

Prints one JSON line:
  cpu_pct   average CPU over the window, in % of ONE core (100 = one core busy)
  rss_mb    resident set size at the end (VmRSS)
  pss_mb    proportional set size (shared libraries split between processes)
  private_mb  memory only this process uses (Private_Clean + Private_Dirty)
  anon_mb   heap and other anonymous memory (RssAnon)
  file_mb   mapped files: libraries, fonts (RssFile; shared with other apps)
  peak_rss_mb  highest RSS the process ever had (VmHWM)
  threads   thread count
"""
import json
import os
import sys
import time


def cpu_ticks(pid):
    with open(f"/proc/{pid}/stat") as f:
        fields = f.read().rsplit(")", 1)[1].split()
    return int(fields[11]) + int(fields[12])  # utime + stime (fields 14, 15)


def status(pid):
    out = {}
    with open(f"/proc/{pid}/status") as f:
        for line in f:
            k, _, v = line.partition(":")
            out[k] = v.strip()
    return out


def rollup(pid):
    out = {}
    try:
        with open(f"/proc/{pid}/smaps_rollup") as f:
            for line in f:
                parts = line.split()
                if len(parts) >= 3 and parts[2] == "kB":
                    out[parts[0].rstrip(":")] = int(parts[1])
    except OSError:
        pass
    return out


def main():
    pid, seconds = int(sys.argv[1]), float(sys.argv[2])
    label = sys.argv[3] if len(sys.argv) > 3 else str(pid)
    hz = os.sysconf("SC_CLK_TCK")
    t0, c0 = time.monotonic(), cpu_ticks(pid)
    time.sleep(seconds)
    t1, c1 = time.monotonic(), cpu_ticks(pid)
    st, ro = status(pid), rollup(pid)
    kb = lambda s: int(s.split()[0]) if s else 0
    print(json.dumps({
        "label": label,
        "seconds": round(t1 - t0, 1),
        "cpu_pct": round(100.0 * (c1 - c0) / hz / (t1 - t0), 2),
        "rss_mb": round(kb(st.get("VmRSS")) / 1024, 1),
        "pss_mb": round(ro.get("Pss", 0) / 1024, 1),
        "private_mb": round((ro.get("Private_Clean", 0) + ro.get("Private_Dirty", 0)) / 1024, 1),
        "anon_mb": round(kb(st.get("RssAnon")) / 1024, 1),
        "file_mb": round(kb(st.get("RssFile")) / 1024, 1),
        "peak_rss_mb": round(kb(st.get("VmHWM")) / 1024, 1),
        "threads": int(st.get("Threads", "0")),
    }))


if __name__ == "__main__":
    main()
