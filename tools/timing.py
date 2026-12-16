"""Compute the period from all D0 transitions during a steady capture."""
import argparse
import re
import statistics
from pathlib import Path

def extract(text,channel):
    scale=re.search(r"\$timescale\s*(\d+)\s*(\w+)\s*\$end",text)
    if not scale:
        raise ValueError("VCD timescale missing")
    factor=int(scale[1])*{"s":1e3,"ms":1,"us":1e-3,"ns":1e-6,"ps":1e-9,"fs":1e-12}[scale[2]]
    pins={name:code for code,name in re.findall(r"\$var\s+\w+\s+1\s+(\S+)\s+(\S+)",text)}
    if channel not in pins:
        raise ValueError(f"Choose one of {list(pins)} with --channel")
    t=0
    prev=None
    values=[]
    for line in text.splitlines():
        line=line.strip()
        if line.startswith("#"):
            t=int(line[1:])
        elif line and line[0] in "01" and line[1:]==pins[channel]:
            if prev is not None and line[0]!=prev:
                values.append(round(t*factor,9))
            prev=line[0]
    return values

if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("file",type=Path)
    cli.add_argument("--channel",default="D0")
    cli.add_argument("--hz",type=int,choices=[10,25,50,100],default=50)
    cli.add_argument("--skip-ms",type=float,default=0)
    args=cli.parse_args()
    times=[x for x in extract(args.file.read_text(),args.channel) if x>=args.skip_ms]
    if len(times)<2 or times[-1]-times[0]<5000:
        cli.error("Need at least 5 seconds between first and last edge at fixed rate")
    intervals=[b-a for a,b in zip(times,times[1:])]
    target=1000/args.hz
    worst=max(abs(x-target) for x in intervals)
    print(f"n={len(intervals)} nominal={target:g} ms")
    print("min/avg/max/stdev (ms):",*[round(f(intervals),6) for f in
          (min,statistics.mean,max,statistics.pstdev)])
    print(f"max absolute deviation={worst:.6f} ms ({100*worst/target:.3f}%)")
