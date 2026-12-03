import csv,math
from pathlib import Path
src=list(csv.DictReader(Path("contour-final-factory.csv").open()))
by={(int(r["host_rate"]),int(r["program"]),int(r["mode"])):r for r in src}
assert len(by)==len(src)==4824
names={int(r["program"]):r["name"] for r in csv.DictReader(Path("preset-levels-after.csv").open())}
assert len(names)==201
with Path("analog-level-bank.csv").open("w",newline="",encoding="utf-8") as f:
 w=csv.writer(f)
 w.writerow(("host_rate","program","name","historical_rms_dbfs","analog_rms_dbfs","analog_peak_dbfs","delta_db","theoretical_gain_db","candidate_gain_db","candidate_peak_dbfs","residual_db"))
 for rate in (44100,48000,96000):
  for p in range(201):
   a,b=by[rate,p,0],by[rate,p,7]
   ref=float(a["rms_dbfs"]); rms=float(b["rms_dbfs"]); peak=float(b["peak_dbfs"])
   delta=rms-ref; requested=-delta
   gain=min(requested,-3-peak)
   assert all(map(math.isfinite,(ref,rms,peak,gain))) and peak+gain<=-3+1e-9
   w.writerow((rate,p,names[p],ref,rms,peak,delta,requested,gain,peak+gain,delta+gain))
print("PASS: 603 offline gain candidates, no runtime correction")
