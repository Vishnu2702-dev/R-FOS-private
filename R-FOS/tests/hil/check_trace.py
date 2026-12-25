"""Offline rejection screen only. Does not attest to hardware or provenance."""
import csv
import pathlib
import re
import sys

FIELDS="board image_sha256 calibration run metric begin_ns end_ns uncertainty_ns budget_ns".split()
METRICS={"irq","dispatch","context","execution","response"}

def check(stream):
    reader=csv.DictReader(stream)
    if reader.fieldnames!=FIELDS:
        raise ValueError("header mismatch")
    identity=None
    peaks={}
    for number,row in enumerate(reader,2):
        if None in row or any(not x or not x.strip() for x in row.values()):
            raise ValueError(f"row {number} incomplete")
        current=tuple(row[key] for key in FIELDS[:3])
        if identity is None:
            identity=current
        if current!=identity or not re.fullmatch(r"[0-9a-fA-F]{64}",current[1]):
            raise ValueError(f"row {number} provenance mismatch")
        metric=row["metric"]
        if metric not in METRICS:
            raise ValueError(f"row {number} unknown metric")
        values=[row[k] for k in FIELDS[-4:]]
        if not all(re.fullmatch(r"[0-9]+",n) for n in values):
            raise ValueError(f"row {number} invalid counters")
        begin,end,error,budget=map(int,values)
        if end<=begin or budget<=0 or end-begin+error>budget:
            raise ValueError(f"row {number} invalid interval or insufficient margin")
        run=peaks.setdefault(row["run"],{})
        run[metric]=max(run.get(metric,0),end-begin+error)
    if not peaks or any(set(run)!=METRICS for run in peaks.values()):
        raise ValueError("incomplete metric coverage")
    return peaks

if __name__=="__main__":
    if len(sys.argv)!=2:
        sys.exit("usage: check_trace.py capture.csv")
    with pathlib.Path(sys.argv[1]).open(newline="",encoding="utf-8") as source:
        print("Screened maxima including uncertainty in ns",check(source))
