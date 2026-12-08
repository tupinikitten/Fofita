"""Verifica consistencia do SBOM e consulta OSV sem inferir cobertura.
Relatorio de triagem, nao certificacao. Nenhum codigo externo executado.
"""
import datetime
import hashlib
import json
import pathlib
import re
import sys
import urllib.request

def validar(root, bom):
    if (bom.get("bomFormat"), bom.get("specVersion")) != ("CycloneDX", "1.6"):
        raise ValueError("Formato inesperado")
    refs = {bom["metadata"]["component"]["bom-ref"]}
    origins = set()
    files = {}
    for c in bom["components"]:
        ref = c["bom-ref"]
        if ref in refs:
            raise ValueError("Referencia duplicada: " + ref)
        refs.add(ref)
        if c["type"] == "file":
            files[c["name"]] = c
        else:
            origins.add(ref)
    actual = {p.relative_to(root).as_posix(): p for p in root.rglob("*")
              if p.is_file() and p.suffix.lower() in {".dll", ".exe"}}
    if set(files) != set(actual):
        raise ValueError("Inventario de binarios divergente")
    for name, p in actual.items():
        c = files[name]
        if {"alg":"SHA-256","content":hashlib.sha256(p.read_bytes()).hexdigest()} not in c["hashes"]:
            raise ValueError("Hash divergente: " + name)
        if not any(x["name"] == "fofita:origin-ref" and x["value"] in origins
                   for x in c["properties"]):
            raise ValueError("Origem ausente: " + name)

def consultar(query):
    ids = set()
    for _ in range(20):
        req = urllib.request.Request("https://api.osv.dev/v1/query",
            data=json.dumps(query).encode(), headers={"Content-Type":"application/json"},
            method="POST")
        with urllib.request.urlopen(req, timeout=15) as response:
            raw = response.read(8*1024*1024+1)
        if len(raw)>8*1024*1024:
            raise ValueError("Resposta excessiva")
        data = json.loads(raw)
        if not isinstance(data,dict):
            raise ValueError("Resposta invalida")
        ids.update(v["id"] for v in data.get("vulns",[]) if not v.get("withdrawn"))
        token = data.get("next_page_token")
        if not token:
            return sorted(ids)
        query = dict(query,page_token=token)
    raise ValueError("Paginacao incompleta")

# Mapeamento explicito de projetos upstream; versao MSYS2 nao equivale
# necessariamente a codigo upstream por causa de patches do empacotador.
UPSTREAM = {
    "sdl2-compat":"https://github.com/libsdl-org/sdl2-compat",
    "sdl3":"https://github.com/libsdl-org/SDL",
    "sdl2-image":"https://github.com/libsdl-org/SDL_image",
    "libiconv":"https://git.savannah.gnu.org/git/libiconv.git",
    "libpng":"https://github.com/pnggroup/libpng",
    "libjpeg-turbo":"https://github.com/libjpeg-turbo/libjpeg-turbo",
    "libwebp":"https://chromium.googlesource.com/webm/libwebp",
    "libavif":"https://github.com/AOMediaCodec/libavif",
    "libjxl":"https://github.com/libjxl/libjxl",
    "libtiff":"https://gitlab.com/libtiff/libtiff",
    "zlib":"https://github.com/madler/zlib",
    "dav1d":"https://code.videolan.org/videolan/dav1d",
}
def auditar(bom):
    rows=[]
    for c in bom["components"]:
        if c["type"]=="file":
            continue
        name, version, ref=c["name"],c["version"],c["bom-ref"]
        q=None
        if ref.startswith("msys2:"):
            key=name.removeprefix("mingw-w64-x86_64-")
            upstream=UPSTREAM.get(key)
            v=version.rsplit("-",1)[0]
            if upstream and re.fullmatch(r"[0-9]+(?:\.[0-9]+)+",v):
                q={"package":{"ecosystem":"GIT","name":upstream},"version":v}
        elif name in {"FCEUmm","Brickboy DMG","Fofita"}:
            q={"commit":version}
        elif name=="SDL2_image":
            q={"commit":"12cb2e40330d256d9b1329647be8f366546d715c"}
        elif name=="librashader":
            q={"commit":"87e8a97b50516d997defeaa168173dcd185d4022"}
        row={"name":name,"version":version,"query":q,"status":"unmapped","ids":[]}
        if q:
            try:
                row["ids"]=consultar(q)
                row["status"]="matches_review" if row["ids"] else "no_matches_coverage_unknown"
            except Exception as exc:
                row["status"]="query_error"
                row["error"]=type(exc).__name__
        rows.append(row)
    return {"date":datetime.datetime.now(datetime.timezone.utc).isoformat(),
            "source":"https://api.osv.dev/v1/query","scope":"partial; upstream matches require review; MSYS2 patches and Rust transitives not resolved",
            "results":rows}

if __name__=="__main__":
    root=pathlib.Path(sys.argv[1])
    bom=json.loads((root/"SBOM.cdx.json").read_text(encoding="utf-8"))
    validar(root,bom)
    result=auditar(bom)
    (root/"VULNERABILITY-REVIEW.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    for row in result["results"]:
        print(row["name"],row["version"],row["status"],",".join(row["ids"]))
    if any(r["status"] in {"matches_review","query_error","unmapped"} for r in result["results"]):
        print("::warning::Triagem CVE incompleta ou com achados: revisar VULNERABILITY-REVIEW.json")
