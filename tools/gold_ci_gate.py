"""Wait for the exact approved CI campaigns, without promoting or publishing."""
import json
import os
from pathlib import Path
import subprocess
import time

RC1="1c36d7ca930053262ca7a4df06b7471f641fe155"
RC2="2275cbfe3dc1a027f8ce02dcd5a5292a3f1928e1"
RUNS={RC1:[47511624129,47511624174,47511624138,47511624169,47511624142,47511624134],
      RC2:[47512522879,47512522966,47512522933,47512522908,47512522893,47512522956,47512522929]}
REPO=os.environ["GITHUB_REPOSITORY"]

def api(path):
    return json.loads(subprocess.check_output(["gh","api",path],text=True))

def main():
    deadline=time.monotonic()+35*60
    pending={run:sha for sha,runs in RUNS.items() for run in runs}
    completed=[]
    while pending:
        for run,sha in list(pending.items()):
            result=api(f"repos/{REPO}/actions/runs/{run}")
            if result["head_sha"]!=sha:
                raise RuntimeError(f"Incorrect source commit for {run}")
            if result["status"]=="completed":
                if result["conclusion"]!="success":
                    raise RuntimeError(f"Run {run}: {result['conclusion']}")
                completed.append({"run_id":run,"head_sha":sha,"conclusion":"success"})
                del pending[run]
        if pending:
            if time.monotonic()>=deadline:
                raise TimeoutError(f"CI still pending: {list(pending)}")
            print("Pending exact runs:",list(pending),flush=True)
            time.sleep(30)
    artifacts=api(f"repos/{REPO}/actions/runs/47512522879/artifacts?per_page=100")["artifacts"]
    matches=[a for a in artifacts if a["name"]=="Liberty-Mini-Legend-MPC-v1.0.0-RC2-EVALUATION" and not a["expired"]]
    if len(matches)!=1:
        raise RuntimeError("Expected one unexpired RC2 evaluation artifact")
    report={"campaigns":sorted(completed,key=lambda x:x["run_id"]),"rc2_artifact_id":matches[0]["id"],"rc2_artifact_name":matches[0]["name"],"commercial_release":False,"physical_mpc_approved":False}
    Path("gold-ci-evidence.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print("PASS exact RC1 and RC2 workflows and RC2 artifact identity")

if __name__=="__main__":
    main()
