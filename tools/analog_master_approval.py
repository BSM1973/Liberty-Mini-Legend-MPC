"""Aggregate real CI measurements; fail closed on missing or invalid coverage."""
import csv
import json
import math
from pathlib import Path

RATES = (44100, 48000, 96000)
def load(name):
    with Path(name).open(newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))

def coverage(rows, fields, expected):
    keys = [tuple(int(r[k]) for k in fields) for r in rows]
    assert len(keys) == len(set(keys)) and set(keys) == expected, fields

def finite(rows, fields):
    assert all(math.isfinite(float(r[k])) for r in rows for k in fields), fields

manifest = json.loads(Path("plugins/MiniLegend/plugin.json").read_text())
assert manifest["version"] == "0.6.2", "Only v0.6.2 authorized for this build"
gain = load("analog-gain-factory.csv")
coverage(gain, ("host_rate", "program"), {(r,p) for r in RATES for p in range(201)})
finite(gain, ("raw_delta_db","actual_gain_db","residual_db","peak_dbfs","waveform_error"))
assert all(abs(float(r["residual_db"])) < .06 and float(r["peak_dbfs"]) <= -3+1e-5 and 0 <= float(r["waveform_error"]) < 2e-6 for r in gain)
trans = load("analog-gain-transitions.csv")
coverage(trans, ("host_rate","block_size"), {(r,b) for r in RATES for b in (32,64,128,512)})
finite(trans, ("max_gain_step","final_gain"))
assert all(0 <= float(r["max_gain_step"]) < .003 and float(r["final_gain"]) == 1 for r in trans)
factory = load("contour-final-factory.csv")
coverage(factory, ("host_rate","program","mode"), {(r,p,m) for r in RATES for p in range(201) for m in range(8)})
finite(factory, ("rms_dbfs","peak_dbfs","delta_db","ns_per_host_sample"))
assert all(float(r["peak_dbfs"]) <= 1e-8 and float(r["ns_per_host_sample"]) > 0 for r in factory)
endurance = load("contour-final-endurance.csv")
coverage(endurance, ("host_rate","block_size"), {(r,b) for r in RATES for b in (32,64,128,512)})
finite(endurance, ("peak","tail_energy","ns_per_host_sample"))
assert all(int(r["recoveries"]) == 0 and int(r["held_after_panic"]) == 0 and 0 <= float(r["tail_energy"]) < 1e-7 for r in endurance)
spectrum = load("contour-final-spectrum.csv")
coverage(spectrum, ("host_rate","mode"), {(r,m) for r in RATES for m in range(8)})
finite(spectrum, ("centroid_hz","low_band_ratio","mid_band_ratio","high_band_ratio"))
result = {
    "version": manifest["version"],
    "status": "software_checks_passed",
    "phase_0_6_authorized": True,
    "phase_0_7_authorized": False,
    "physical_mpc_approved": False,
    "listening_approved": False,
    "gain": {
        "cases": len(gain),
        "max_abs_residual_db": max(abs(float(r["residual_db"])) for r in gain),
        "max_peak_dbfs": max(float(r["peak_dbfs"]) for r in gain),
        "max_waveform_error": max(float(r["waveform_error"]) for r in gain),
        "raw_cases_over_3db": sum(abs(float(r["raw_delta_db"])) > 3 for r in gain),
    },
    "transition_cases": len(trans),
    "factory_cases": len(factory),
    "endurance_cases": len(endurance),
    "spectrum_cases": len(spectrum),
    "scope": "Offline CI measurements; no physical MPC or listening approval."
}
Path("analog-master-approval.json").write_text(json.dumps(result, indent=2, ensure_ascii=False, allow_nan=False)+"\n", encoding="utf-8")
print("PASS: analog master software measurements; stop before v0.6")
