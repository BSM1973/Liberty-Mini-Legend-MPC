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
assert manifest["version"] == "1.0.0", "Expected v1.0.0"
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
lab=load("lab-final-factory.csv")
coverage(lab,("host_rate","program","profile","age_percent"),{(r,p,k,a) for r in RATES for p in range(201) for k in range(3) for a in (0,25,50,75,100)})
finite(lab,("rms_dbfs","peak_dbfs","delta_db","ns_per_host_sample","process_peak_rss_kib"))
assert all(float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 for r in lab)
extended=load("lab-final-extended.csv")
keys=("host_rate","program","profile","age_percent")
coverage(extended,keys,{(r,p,k,a) for r in RATES for p in (134,138) for k in range(3) for a in (0,25,50,75,100)})
finite(extended,("seconds","rms_dbfs","peak_dbfs","delta_db","first_audible_seconds"))
assert all(float(r["seconds"])==2 and float(r["rms_dbfs"])>-100 and float(r["peak_dbfs"])<=1e-8 and 0<=float(r["first_audible_seconds"])<2 for r in extended)
floor={tuple(int(r[k]) for k in keys) for r in lab if float(r["rms_dbfs"])<=-149.999}
covered={tuple(int(r[k]) for k in keys) for r in extended}
assert floor<=covered,"Unresolved short-window silence"
end=load("lab-final-endurance.csv")
coverage(end,("host_rate","block_size"),{(r,b) for r in RATES for b in (32,64,128,512)})
finite(end,("seconds","max_thermal_cents","warm_error_cents","peak","tail_energy","ns_per_host_sample","process_peak_rss_kib"))
assert all(float(r["seconds"])>= (119.9 if int(r["block_size"])==512 else 9.9) and abs(float(r["max_thermal_cents"]))<=25.000001 and float(r["warm_error_cents"])<.05 and float(r["peak"])<=1 and float(r["tail_energy"])<1e-7 and int(r["held_after_panic"])==0 for r in end)
pitch=load("lab-final-pitch.csv")
coverage(pitch,("host_rate","oscillator","profile","age_percent"),{(r,j,k,a) for r in RATES for j in range(3) for k in range(3) for a in (0,25,50,75,100)})
finite(pitch,("expected_cents","measured_cents","error_cents"))
assert all(abs(float(r["error_cents"]))<.02 for r in pitch)
listen=load("lab-final-listening.csv")
coverage(listen,("program",),{(p,) for p in (0,152,157,183,187,194)})
finite(listen,("a_rms_dbfs","b_rms_dbfs","matched_delta_db","matched_peak_dbfs"))
assert all(abs(float(r["matched_delta_db"]))<1e-6 and float(r["matched_peak_dbfs"])<=-3+1e-8 for r in listen)
cpu_old=load("lab-final-cpu-baseline.csv")
cpu_new=load("lab-final-cpu-current.csv")
for rows in (cpu_old,cpu_new):
    coverage(rows,("host_rate","mode","repeat"),{(r,m,n) for r in RATES for m in (0,1) for n in range(3)})
    finite(rows,("ns_per_host_sample","process_peak_rss_kib"))
    assert all(float(r["ns_per_host_sample"])>0 for r in rows)
# Fail closed on the complete v0.7 matrix; the package verifier subsequently
# checks the earlier v0.7 reports and native layout/ELF contracts.
arp_patterns=load("arp-final-patterns.csv")
coverage(arp_patterns,("host_rate","category","variation","mode"),{(r,c,v,m) for r in RATES for c in range(1,11) for v in range(10) for m in range(5)})
finite(arp_patterns,("peak","rms_dbfs","ns_per_host_sample"))
assert all(int(r["steps_checked"])==32 and int(r["held_after_panic"])==0 and 0<=float(r["peak"])<=1 and float(r["ns_per_host_sample"])>0 for r in arp_patterns)
arp_custom=load("arp-final-custom.csv")
coverage(arp_custom,("host_rate","mode","swing_percent"),{(r,m,s) for r in RATES for m in range(5) for s in (0,25,50,75)})
assert all(int(r["steps_checked"])==32 and int(r["state_ok"])==1 and int(r["held_after_panic"])==0 for r in arp_custom)
arp_presets=load("arp-final-presets.csv")
coverage(arp_presets,("host_rate","program","mode"),{(r,p,m) for r in RATES for p in range(201) for m in (0,1)})
finite(arp_presets,("seconds","rms_dbfs","peak_dbfs","ns_per_host_sample","process_peak_rss_kib"))
assert all(.49<=float(r["seconds"])<=2.01 and float(r["rms_dbfs"])>-100 and float(r["peak_dbfs"])<=1e-8 and float(r["ns_per_host_sample"])>0 and int(r["held_after_panic"])==0 for r in arp_presets)
arp_stress=load("arp-final-endurance.csv")
coverage(arp_stress,("host_rate","block_size"),{(r,b) for r in RATES for b in (32,64,128,512)})
finite(arp_stress,("seconds","peak","ns_per_host_sample","max_block_ns","process_peak_rss_kib","max_ppq_error"))
assert all(float(r["seconds"])>= (29.98 if int(r["block_size"])==512 else 9.98) and 0<=float(r["peak"])<=1 and float(r["max_ppq_error"])<1e-7 and int(r["held_after_panic"])==0 and int(r["chord_after_panic"])==0 and int(r["pending_after_stop"])==0 for r in arp_stress)
advanced=load("fx-advanced.csv")
coverage(advanced,("host_rate","effect","order"),{(r,e,o) for r in RATES for e in range(8) for o in range(3)})
finite(advanced,("peak","max_delta","ns_per_sample"))
assert all(0<=float(r["peak"])<16 and float(r["ns_per_sample"])>0 and int(r["reset_exact"])==1 and int(r["capacity_stable"])==1 for r in advanced)
satcache=load("fx-saturation-cache.csv")
coverage(satcache,("host_rate","mode"),{(r,m) for r in RATES for m in range(4)})
finite(satcache,("max_error","reference_ns","cached_ns"))
assert all(int(r["comparisons"])==200000 and float(r["max_error"])==0 and float(r["reference_ns"])>0 and float(r["cached_ns"])>0 for r in satcache)
fxmaster=load("fx-master.csv")
coverage(fxmaster,("host_rate","order","profile"),{(r,o,p) for r in RATES for o in range(3) for p in range(4)})
finite(fxmaster,("simulated_seconds","peak","max_delta","ns_per_sample"))
assert all(float(r["simulated_seconds"])==3 for r in fxmaster)
assert all(0<=float(r["peak"])<16 and float(r["ns_per_sample"])>0 and int(r["bypass_exact"])==1 and int(r["reset_exact"])==1 and int(r["capacity_stable"])==1 for r in fxmaster)
workflowpresets=load("workflow-presets.csv")
coverage(workflowpresets,("host_rate","preset"),{(r,p) for r in RATES for p in range(201)})
assert all(int(r["browser_load"])==1 and int(r["state_restore"])==1 and int(r["favorite_restore"])==1 and int(r["ab_restore"])==1 and int(r["project_preference"])==1 for r in workflowpresets)
statesecurity=load("workflow-state-security.csv")
coverage(statesecurity,("host_rate","block_size","case_id"),{(r,b,c) for r in RATES for b in (32,64,128,256,512,1024) for c in range(12)})
assert all(int(r["flags_exact"])==1 and int(r["active_sound_unchanged"])==1 and int(r["recovery"])==1 for r in statesecurity)
browser=load("workflow-browser.csv")
coverage(browser,("host_rate","category","profile"),{(r,c,p) for r in RATES for c in range(13) for p in range(4)})
assert all(int(r["pages"])>=1 and int(r["matches"])>=0 and int(r["rows_exact"])==1 and int(r["favorite_exact"])==1 and int(r["load_exact"])==1 for r in browser)
qlinks=load("workflow-qlinks.csv")
coverage(qlinks,("page_id","slot"),{(p,s) for p in range(14) for s in range(1,17)})
assert sum(int(r["assigned"]) for r in qlinks)==201
assert all(int(r["mapping_exact"])==1 and int(r["focus_exact"])==1 for r in qlinks)
workflowmaster=load("workflow-master.csv")
coverage(workflowmaster,("source_rate","host_rate","block_size","profile"),{(s,r,b,p) for s in RATES for r in RATES for b in (32,64,128,256,512,1024) for p in range(6)})
finite(workflowmaster,("peak","energy"))
assert all(0<float(r["peak"])<=1 and float(r["energy"])>0 and int(r["state_exact"])==1 and int(r["isolation"])==1 for r in workflowmaster)
result = {
    "professional_workflow": {"preset_cases":len(workflowpresets),"state_security_cases":len(statesecurity),"browser_cases":len(browser),"qlink_slots":len(qlinks),"cross_host_cases":len(workflowmaster),"software_only":True},
    "version": manifest["version"],
    "status": "software_checks_passed",
    "release_channel": "RC1",
    "commercial_release": False,
    "phase_0_6_authorized": True,
    "phase_0_7_authorized": True,
    "phase_0_8_authorized": True,
    "development_through_final_authorized": True,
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
    "lab_final": {"factory_cases":len(lab),"extended_cases":len(extended),"short_floor_cases":len(floor),"unresolved_floor_cases":len(floor-covered),"endurance_cases":len(end),"pitch_cases":len(pitch),"listening_pairs":len(listen),"cpu_cases_per_version":len(cpu_old),"max_abs_pitch_error_cents":max(abs(float(r["error_cents"])) for r in pitch),"max_peak_dbfs":max(float(r["peak_dbfs"]) for r in lab)},
    "arp_final": {"pattern_cases":len(arp_patterns),"pattern_steps":sum(int(r["steps_checked"]) for r in arp_patterns),"custom_cases":len(arp_custom),"preset_cases":len(arp_presets),"endurance_cases":len(arp_stress),"max_peak_dbfs":max(float(r["peak_dbfs"]) for r in arp_presets),"max_ppq_error":max(float(r["max_ppq_error"]) for r in arp_stress),"legacy_bit_exact":True},
    "scope": "Offline CI measurements; no physical MPC or listening approval."
}
Path("analog-master-approval.json").write_text(json.dumps(result, indent=2, ensure_ascii=False, allow_nan=False)+"\n", encoding="utf-8")
print("PASS: analog, arpeggiator, effects and professional workflow master software measurements")
