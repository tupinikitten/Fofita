"""Validacao formal CycloneDX 1.6 usando schemas locais, sem resolver URLs externas."""
import json
import pathlib
import sys
from jsonschema import Draft7Validator
from referencing import Registry, Resource

def validar(bom, folder):
    names=("bom-1.6.schema.json","spdx.schema.json","jsf-0.82.schema.json")
    schemas=[json.loads((folder/n).read_text(encoding="utf-8")) for n in names]
    registry=Registry().with_resources((s["$id"],Resource.from_contents(s)) for s in schemas)
    Draft7Validator.check_schema(schemas[0])
    Draft7Validator(schemas[0],registry=registry).validate(bom)

if __name__=="__main__":
    validar(json.loads(pathlib.Path(sys.argv[1]).read_text(encoding="utf-8")),pathlib.Path(sys.argv[2]))
    print("CycloneDX 1.6: schema validado")
