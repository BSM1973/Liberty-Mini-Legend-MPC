"""Check the frozen hardware assignment contract independently of skin.py."""
import csv,json,re
from pathlib import Path
skin=Path("plugins/MiniLegend/skins")
tabs=json.loads((skin/"TUI.json").read_text(encoding="utf-8"))["pageData"]["tabs"]
q=json.loads((skin/"Q-Links.json").read_text(encoding="utf-8"))
main=[22,23,24,31,16,17,18,19,25,26,27,32,28,29,30,33]
expected=[
 ("PRINCIPAL",1,1,main),
 ("LABO",2,1,[34,35,37,540,0,36,31,541,11,20,5,542,14,22,32,-1]),
 ("MODULATION",3,1,[45+j*7+field for field in (0,5,1,6) for j in range(4)]),
 ("ADSR",3,2,[77+j*7+field for field in (0,1,2,3) for j in range(4)]),
 ("MATRICE 01-08",3,3,[109+j*4+field for field in (1,3) for j in range(8)]),
 ("MATRICE 09-16",3,4,[109+(8+j)*4+field for field in (1,3) for j in range(8)]),
 ("ARPÉGIATEUR",4,1,[193,194,195,196,197,198,199,200,201,202,431,365,432,-1,-1,-1]),
 ("PAS 17-32",4,2,[193,194,195,196,197,198,199,200,201,202,431,365,432,-1,-1,-1]),
 ("MOTIFS",4,3,[365,366,193,196,198,199,433,547,548,549,550,551]),
 ("EFFETS",5,1,[437,443,452,457,438,444,453,458,439,445,454,459,441,449,455,461]),
 ("COULEUR",5,2,[463,468,475,482,464,469,476,483,465,470,477,484,466,473,480,485]),
 ("PRÉRÉGLAGES",6,1,[487,488,489,493]),
 ("RÉGLAGES",6,2,[6,26,29,37,5,32,34,1,31,525,526,527,528,529,530,531]),
]
def ids(e):
 return {int(m.group(1)) for pair in e["handle remapping"]["map"] if (m:=re.fullmatch(r"Parameter (\d+)",pair["value"]))}
def focus(tab):
 return set().union(*(ids(e) for e in tab["componentDefinition"]["componentsData"] if e["bounds"]["acceptsHWFocus"]=="Yes"))
entries=q["Screen Mode Q-Links"]["map"]
assert len(tabs)==len(entries)==len(expected)==13
assert len({(e["Tab"],e["SubTab"]) for e in entries})==13
maps={(e["Tab"],e["SubTab"]):e for e in entries}
rows=[]
def check_map(page_id,name,tab,sub,values,actual,allowed):
 values=values+[-1]*(16-len(values))
 assert len(values)==16 and set(actual)=={f"Q-Link {s}" for s in range(1,17)}
 used=[v for v in values if v>=0]
 assert len(used)==len(set(used)) and set(used)<=allowed,(name,used,allowed)
 for slot,value in enumerate(values,1):
  assert actual[f"Q-Link {slot}"]==value,(name,slot,value)
  assert value==-1 or 0<=value<552
  rows.append([page_id,name,tab,sub,slot,(slot-1)%4+1,(slot-1)//4+1,value,int(value>=0),1,1])
for page_id,((name,tab,sub,values),native) in enumerate(zip(expected,tabs)):
 assert (native["tabName"],native["fnKeyIndex"]+1,native["fnKeySubIndex"]+1)==(name,tab,sub)
 mapping=maps[tab,sub]
 assert mapping["Bank Direction"]=="Column"
 check_map(page_id,name,tab,sub,values,mapping["Q-Links"],focus(native))
check_map(13,"PROGRAMME",0,0,main,q["Program Mode Q-Links"],focus(tabs[0]))
assert len(rows)==224 and sum(r[8] for r in rows)==201
with Path("workflow-qlinks.csv").open("w",encoding="utf-8",newline="") as out:
 w=csv.writer(out);w.writerow(["page_id","page","tab","subtab","slot","bank","position","parameter","assigned","mapping_exact","focus_exact"]);w.writerows(rows)
print("PASS: 224 Q-Link slots, 201 assignments, 23 unused slots, 13 screen pages plus program mode; exact order and focus bindings")
