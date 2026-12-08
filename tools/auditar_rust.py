"""Triagem conservadora de todo Cargo.lock (inclusive dependencias nao compiladas)."""
import datetime
import json
import pathlib
import re
import sys
import tomllib
import urllib.request

def query_batch(queries):
    req=urllib.request.Request("https://api.osv.dev/v1/querybatch",
        data=json.dumps({"queries":queries}).encode(),
        headers={"Content-Type":"application/json"},method="POST")
    with urllib.request.urlopen(req,timeout=30) as response:
        raw=response.read(8*1024*1024+1)
    if len(raw)>8*1024*1024:
        raise ValueError("Resposta excessiva")
    results=json.loads(raw)["results"]
    if len(results)!=len(queries):
        raise ValueError("Quantidade de respostas divergente")
    return results

def auditar(lock, compilados):
    rows=[]
    for p in lock["package"]:
        source=p.get("source","")
        q=None
        if source=="registry+https://github.com/rust-lang/crates.io-index" or source=="registry+https://index.crates.io/":
            q={"package":{"ecosystem":"crates.io","name":p["name"]},"version":p["version"]}
        elif source.startswith("git+") and re.search(r"#[0-9a-f]{40}$",source):
            q={"commit":source.rsplit("#",1)[1]}
        rows.append({"name":p["name"],"version":p["version"],"source":source,
                     "checksum":p.get("checksum"),"build_observed": (p["name"],p["version"]) in compilados,"query":q,"ids":[],"status":"unmapped"})
    pending=[r for r in rows if r["query"]]
    for start in range(0,len(pending),50):
        batch=pending[start:start+50]
        try:
            results=query_batch([r["query"] for r in batch])
            for r,result in zip(batch,results):
                ids={v["id"] for v in result.get("vulns",[])}
                token=result.get("next_page_token")
                for _ in range(20):
                    if not token:
                        break
                    result=query_batch([dict(r["query"],page_token=token)])[0]
                    ids.update(v["id"] for v in result.get("vulns",[]))
                    token=result.get("next_page_token")
                r["ids"]=sorted(ids)
                r["status"]="incomplete" if token else ("matches_review" if ids else "no_matches_coverage_unknown")
        except Exception as exc:
            for r in batch:
                if r["status"]=="unmapped":
                    r["status"]="query_error"
                    r["error"]=type(exc).__name__
    return {"date":datetime.datetime.now(datetime.timezone.utc).isoformat(),
            "source":"https://api.osv.dev/v1/querybatch",
            "scope":"entire pinned Cargo.lock; includes optional and target-specific packages, compiler artifacts observed by name/version; not proof of runtime linkage",
            "results":rows}

if __name__=="__main__":
    root=pathlib.Path(sys.argv[1])
    base=root/"licenses/librashader"
    metadata=json.loads((base/"cargo-metadata.json").read_text(encoding="utf-8"))
    packages={p["id"]:(p["name"],p["version"]) for p in metadata["packages"]}
    observed=set()
    with (base/"cargo-build.jsonl").open(encoding="utf-8") as stream:
        for line in stream:
            obj=json.loads(line)
            if obj.get("reason")=="compiler-artifact":
                observed.add(obj["package_id"])
    if not observed or observed-packages.keys():
        raise ValueError("Inventario de compilacao incompleto")
    with (base/"Cargo.lock").open("rb") as file:
        report=auditar(tomllib.load(file),{packages[i] for i in observed})
    (root/"RUST-VULNERABILITY-REVIEW.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    for r in report["results"]:
        if r["status"]!="no_matches_coverage_unknown":
            print("Rust",r["name"],r["version"],r["status"],"compiled="+str(r["build_observed"]),",".join(r["ids"]))
    print("Rust summary", {s:sum(r["status"]==s for r in report["results"]) for s in sorted({r["status"] for r in report["results"]})})
