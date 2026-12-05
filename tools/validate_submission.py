#!/usr/bin/env python3
"""Check a data submission folder against data/schema.md. Standard library only. Licence: MIT.
Usage: python3 tools/validate_submission.py data/submissions/<folder> [more folders...]
Exit code 0 = valid, 1 = errors found."""
import csv, os, re, sys
from datetime import datetime

SITE_REQ = ["submission_id", "contributor_id", "device_id", "country", "state", "setting", "room_type",
            "cooking_fuels", "generator_nearby", "sensor_model", "sensing_material", "fabrication_method",
            "firmware_version", "r_load_ohm", "reference_meter", "start_date", "end_date", "consent_obtained"]
LOG_REQ = ["timestamp_utc", "vout_v", "rs_ohm", "response", "state", "quality_flag"]
STATES = {"WARMUP", "NORMAL", "WARNING", "ALARM", "FAULT"}
FLAGS = {"0", "1", "2", "3", "4"}
# Personal data that must never appear
FORBIDDEN_COLS = {"name", "address", "phone", "email", "latitude", "longitude", "lat", "lon", "gps"}
PHONE_RE = re.compile(r"(\+?234|0)[789][01]\d{8}")
EMAIL_RE = re.compile(r"[\w.+-]+@[\w-]+\.[\w.]+")


def _num(v):
    try:
        float(v); return True
    except ValueError:
        return False


def check_privacy(rows, where, errs):
    for i, r in enumerate(rows, 2):
        for k, v in r.items():
            if v and (PHONE_RE.search(v) or EMAIL_RE.search(v)):
                errs.append(f"{where} line {i}: column '{k}' looks like a phone number or email; remove it")


def validate(folder):
    errs = []
    name = os.path.basename(os.path.normpath(folder))
    if not re.fullmatch(r"\d{8}_[A-Za-z0-9-]+_[A-Za-z0-9-]+", name):
        errs.append(f"folder name '{name}' should be YYYYMMDD_<contributor-id>_<device-id>")
    for fname, req in (("site.csv", SITE_REQ), ("log.csv", LOG_REQ)):
        path = os.path.join(folder, fname)
        if not os.path.exists(path):
            errs.append(f"missing {fname}"); continue
        with open(path, newline="", encoding="utf-8") as f:
            rd = csv.DictReader(f); rows = list(rd); cols = rd.fieldnames or []
        bad = FORBIDDEN_COLS.intersection(c.lower() for c in cols)
        if bad:
            errs.append(f"{fname}: remove personal-data columns {sorted(bad)}")
        missing = [c for c in req if c not in cols]
        if missing:
            errs.append(f"{fname}: missing columns {missing}"); continue
        if not rows:
            errs.append(f"{fname}: no data rows"); continue
        check_privacy(rows, fname, errs)
        if fname == "site.csv":
            r = rows[0]
            if r["submission_id"] != name:
                errs.append("site.csv: submission_id must equal the folder name")
            if r["consent_obtained"].strip().lower() != "yes":
                errs.append("site.csv: consent_obtained must be 'yes'")
            if not _num(r["r_load_ohm"]):
                errs.append("site.csv: r_load_ohm must be a number")
            for k in ("start_date", "end_date"):
                try: datetime.strptime(r[k], "%Y-%m-%d")
                except ValueError: errs.append(f"site.csv: {k} must be YYYY-MM-DD")
        else:
            for i, r in enumerate(rows, 2):
                try: datetime.fromisoformat(r["timestamp_utc"].replace("Z", "+00:00"))
                except ValueError: errs.append(f"log.csv line {i}: bad timestamp_utc"); continue
                for k in ("vout_v", "rs_ohm", "response"):
                    if not _num(r[k]): errs.append(f"log.csv line {i}: {k} must be a number")
                if r["state"] not in STATES: errs.append(f"log.csv line {i}: state must be one of {sorted(STATES)}")
                if r["quality_flag"] not in FLAGS: errs.append(f"log.csv line {i}: quality_flag must be 0-4")
                if len(errs) > 50: errs.append("too many errors; stopping"); return errs
    return errs


def main(argv):
    if not argv:
        print(__doc__); return 1
    failed = False
    for folder in argv:
        errs = validate(folder)
        print(("OK   " if not errs else "FAIL ") + folder)
        for e in errs: print("   - " + e)
        failed |= bool(errs)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
