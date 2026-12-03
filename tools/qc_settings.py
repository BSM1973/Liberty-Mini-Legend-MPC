from pathlib import Path
import json
p=Path("plugins/MiniLegend")
# Locate generated skin directory as declared by skin generator.
files=list(p.rglob("TUI.json"))
assert files, "TUI not generated"
found=False
for file in files:
 data=json.loads(file.read_text(encoding="utf-8"))
 tabs=data.get("pageData",{}).get("tabs",[])
 matches=[t for t in tabs if t.get("tabName")=="RÉGLAGES"]
 if not matches:continue
 assert len(matches)==1
 tab=matches[0]
 assert tab["fnKeyIndex"]==5 and tab["fnKeySubIndex"]==1
 assert len(tabs)==13
 assert len({(t["fnKeyIndex"],t["fnKeySubIndex"]) for t in tabs})==13
 # Original parameter IDs encoded in each native control component name.
 body=json.dumps(tab,ensure_ascii=False)
 for i in (6,37,5,1,26,29,32,34,31,525,526,527,528,529,530,531,532,533,534,535,536,537,538,539,543,544,545,546):
  assert f"RÉGLAGES_control{i}" in body
  assert f"Parameter {i}" in body
 assert (file.parent/"RÉGLAGES.png").is_file()
 q=json.loads((file.parent/"Q-Links.json").read_text(encoding="utf-8"))
 entries=q["Screen Mode Q-Links"]["map"]
 settings=[x for x in entries if x["Tab"]==6 and x["SubTab"]==2]
 assert len(settings)==1
 assert {v for v in settings[0]["Q-Links"].values() if v>=0}=={6,37,5,1,26,29,32,34,31,525,526,527,528,529,530,531}
 found=True
if not found:raise AssertionError("Settings tab missing")
print("PASS: 13 unique native tabs, Settings binds twenty-eight controls and sixteen Q-Links")
