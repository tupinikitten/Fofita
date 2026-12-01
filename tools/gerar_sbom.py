"""Inventário CycloneDX 1.6 dos binários efetivamente empacotados.
Não confundir inventário com análise de vulnerabilidades ou atestação.
"""
import hashlib
import json
import pathlib
import sys

def gerar(root, owners, commit):
    packages = dict(line.split(maxsplit=1) for line in
                    (root / "BUILD-PACKAGES.txt").read_text(encoding="utf-8").splitlines() if line)
    mapping = dict(line.split("\t", 1) for line in owners.read_text(encoding="utf-8").splitlines() if line)
    known = {
        "SDL2_image.dll": ("SDL2_image", "2.8.12", "https://github.com/libsdl-org/SDL_image"),
        "Fofita.exe": ("Fofita", commit, "https://github.com/tupinikitten/Fofita"),
        "librashader.dll": ("librashader", "0.12.0", "https://github.com/SnowflakePowered/librashader"),
        "cores/fceumm_libretro.dll": ("FCEUmm", "fb919fb6fa881aaa6279b765d480220579e5c606", "https://github.com/libretro/libretro-fceumm"),
    }
    components = {}
    binaries = []
    for path in sorted(root.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in {".dll", ".exe"}:
            continue
        rel = path.relative_to(root).as_posix()
        if rel in known:
            name, version, url = known[rel]
            ref = "source:" + name
            comp = {"type": "application" if name == "Fofita" else "library", "name": name,
                    "version": version, "bom-ref": ref,
                    "externalReferences": [{"type": "vcs", "url": url}]}
        elif rel in mapping and mapping[rel] in packages:
            name = mapping[rel]
            version = packages[name]
            ref = "msys2:" + name
            comp = {"type": "library", "name": name, "version": version, "bom-ref": ref,
                    "externalReferences": [{"type": "website", "url": "https://packages.msys2.org/package/" + name}]}
        else:
            raise ValueError("Binario sem origem registrada: " + rel)
        components[ref] = comp
        binaries.append({"type": "file", "name": rel, "bom-ref": "file:" + rel,
                         "hashes": [{"alg": "SHA-256", "content": hashlib.sha256(path.read_bytes()).hexdigest()}],
                         "properties": [{"name": "fofita:origin-ref", "value": ref}]})
    if not all(any(b["name"] == name for b in binaries) for name in known):
        raise ValueError("Binario principal ausente")
    components["source:Brickboy"] = {"type":"library","name":"Brickboy DMG",
        "version":"befc4d78c3d236ad029222504a79cd1bdb5e1ab3","bom-ref":"source:Brickboy",
        "externalReferences":[{"type":"vcs","url":"https://github.com/kathoc/brickboy-dmg-shader"}]}
    return {"bomFormat": "CycloneDX", "specVersion": "1.6", "version": 1,
            "metadata": {"component": {"type": "application", "name": "Fofita Windows package",
                          "version": commit, "bom-ref": "package"}},
            "components": list(components.values()) + binaries,
            "compositions": [{"aggregate":"incomplete","assemblies":["package"]}]}

if __name__ == "__main__":
    root = pathlib.Path(sys.argv[1])
    result = gerar(root, pathlib.Path(sys.argv[2]), sys.argv[3])
    (root / "SBOM.cdx.json").write_text(json.dumps(result, indent=2)+"\n", encoding="utf-8")
