#!/usr/bin/env python3
"""Fit the power-law calibration C = a * S^b for a MOS gas alarm.

Input: a CSV with at least two columns:
  response   - S = R0/Rs logged by the device (column 'response' in the device log)
  ref_ppm    - concentration from a calibrated reference meter at the same time

Usage:
  python3 tools/calibrate.py data/example_calibration.csv
  python3 tools/calibrate.py my_log.csv --min-ppm 5

Prints CAL_A and CAL_B for config.h, the fit quality (R^2 in log space) and
suggested WARN/ALARM thresholds for chosen ppm levels. Uses only the Python
standard library. Licence: MIT.
"""
import argparse, csv, math, sys


def fit_power_law(s_values, c_values):
    """Least-squares fit of log(C) = log(a) + b*log(S). Returns a, b, r2, n."""
    pts = [(math.log(s), math.log(c)) for s, c in zip(s_values, c_values) if s > 0 and c > 0]
    n = len(pts)
    if n < 3:
        raise ValueError("need at least 3 points with S > 0 and ppm > 0")
    mx = sum(p[0] for p in pts) / n
    my = sum(p[1] for p in pts) / n
    sxx = sum((p[0] - mx) ** 2 for p in pts)
    if sxx == 0:
        raise ValueError("all response values are identical; cannot fit")
    sxy = sum((p[0] - mx) * (p[1] - my) for p in pts)
    b = sxy / sxx
    loga = my - b * mx
    ss_tot = sum((p[1] - my) ** 2 for p in pts)
    ss_res = sum((p[1] - (loga + b * p[0])) ** 2 for p in pts)
    r2 = 1 - ss_res / ss_tot if ss_tot > 0 else float("nan")
    return math.exp(loga), b, r2, n


def response_for_ppm(ppm, a, b):
    """Invert C = a*S^b to get the response S that corresponds to a concentration."""
    return (ppm / a) ** (1 / b)


def read_csv(path, min_ppm):
    s, c = [], []
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            try:
                sv, cv = float(row["response"]), float(row["ref_ppm"])
            except (KeyError, ValueError):
                continue
            if cv >= min_ppm:
                s.append(sv); c.append(cv)
    return s, c


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("csv")
    ap.add_argument("--min-ppm", type=float, default=0.0, help="ignore reference readings below this")
    ap.add_argument("--warn-ppm", type=float, default=None, help="concentration for the WARNING threshold")
    ap.add_argument("--alarm-ppm", type=float, default=None, help="concentration for the ALARM threshold")
    args = ap.parse_args(argv)

    s, c = read_csv(args.csv, args.min_ppm)
    a, b, r2, n = fit_power_law(s, c)
    print(f"points used : {n}")
    print(f"#define CAL_A  {a:.6g}f")
    print(f"#define CAL_B  {b:.6g}f")
    print(f"R^2 (log-log): {r2:.3f}")
    if r2 < 0.9:
        print("WARNING: poor fit. Check warm-up, humidity and that both logs share the same clock.")
    for name, ppm in (("WARN_ON", args.warn_ppm), ("ALARM_ON", args.alarm_ppm)):
        if ppm:
            print(f"#define {name}  {response_for_ppm(ppm, a, b):.3f}f   // = {ppm:g} ppm on this fit")
    print("Choose WARN/ALARM ppm levels from current national or WHO guidance, not from this script.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
