"""Inventario estatico PE, sem executar os binarios analisados."""
import json
import pathlib
import re
import subprocess
import sys

def analisar(root):
    paths = sorted(p for p in root.rglob("*") if p.is_file() and p.suffix.lower() in {".exe", ".dll"})
    by_name = {}
    for p in paths:
        by_name.setdefault(p.name.lower(), []).append(p.relative_to(root).as_posix())
    rows = []
    for p in paths:
        result = subprocess.run(["objdump", "-p", str(p)], check=True,
                                capture_output=True, text=True, errors="replace", timeout=30)
        output = result.stdout
        if "file format pei-x86-64" not in output:
            raise ValueError("PE x64 esperado: " + str(p))
        imports = sorted(set(re.findall(r"^\s*DLL Name:\s*([^\r\n]+)", output, re.M)))
        flags = re.search(r"^DllCharacteristics\s+([0-9a-fA-F]+)", output, re.M)
        if not flags:
            raise ValueError("DllCharacteristics ausente: " + str(p))
        mask = int(flags.group(1), 16)
        rows.append({"file":p.relative_to(root).as_posix(),
                     "imports":[{"name":i,"package_candidates":by_name.get(i.lower(),[])} for i in imports],
                     "mitigations":{"dynamic_base":bool(mask&0x40),"nx_compat":bool(mask&0x100),
                                    "high_entropy_va":bool(mask&0x20),"guard_cf_flag":bool(mask&0x4000)}})
    return {"scope":"static PE import table and header flags only; external imports not verified; runtime loads and malware not assessed","binaries":rows}

if __name__ == "__main__":
    root=pathlib.Path(sys.argv[1])
    data=analisar(root)
    (root/"PE-IMPORTS.json").write_text(json.dumps(data,indent=2)+"\n",encoding="utf-8")
    for row in data["binaries"]:
        print("PE",row["file"],len(row["imports"]),"imports",row["mitigations"])
