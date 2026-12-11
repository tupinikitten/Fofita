#!/usr/bin/env python3
"""Gera previa_mundo.h (tabelas da cena da previa do editor de efeitos).

Fonte unica da composicao: recortes selecionados de ui/preview/scene.png
(Sprout Lands, Cup Nooble; ver ui/preview/LICENSE.txt). Nenhum asset novo.
Uso: python3 tools/gerar_previa_mundo.py [--png saida.png]
O --png (opcional, requer Pillow) renderiza o mundo inteiro para conferencia.
"""
import sys

W, H = 320, 288
CHAVE = (192, 212, 112)  # cor do chao; pixels iguais sao transparentes nos recortes

# nome: (sx, sy, w, h, chao, solido(x, y, w, h) relativo ao objeto ou None)
TIPOS = {
    "ARV_ALTA": (3, 0, 16, 28, 0, (5, 20, 6, 6)),
    "ARV_GRANDE": (109, 5, 29, 32, 0, (10, 24, 9, 6)),
    "ARV_MACA": (126, 50, 28, 35, 0, (10, 27, 9, 6)),
    "ROCHA": (75, 13, 17, 14, 0, (1, 5, 15, 8)),
    "ARBUSTO": (7, 79, 18, 17, 0, (1, 6, 16, 9)),
    "CERCA_T": (83, 37, 15, 18, 0, (3, 8, 9, 8)),
    "CERCA": (26, 103, 15, 15, 0, (0, 6, 15, 8)),
    "LAGO": (7, 30, 67, 47, 1, (0, 0, 67, 47)),
    "FLOR_AMARELA": (94, 83, 14, 12, 1, None),
    "FLOR_ROSA": (139, 121, 12, 9, 1, None),
    "COGUMELOS": (9, 121, 16, 15, 1, None),
    "COGUMELO_ROXO": (45, 125, 11, 12, 1, None),
    "TUFO_A": (83, 5, 10, 9, 1, None),
    "TUFO_B": (65, 123, 13, 12, 1, None),
    "TUFO_C": (129, 131, 13, 12, 1, None),
}

OBJ = []  # (tipo, x, y)


def p(t, x, y):
    OBJ.append((t, x, y))


# Fileira de arvores no topo (borda norte da fazenda).
for t, x in [("ARV_GRANDE", 0), ("ARV_ALTA", 32), ("ARV_GRANDE", 50), ("ARV_ALTA", 82),
             ("ARV_GRANDE", 100), ("ARV_ALTA", 132), ("ARV_GRANDE", 150), ("ARV_ALTA", 182),
             ("ARV_GRANDE", 200), ("ARV_ALTA", 232), ("ARV_GRANDE", 250), ("ARV_ALTA", 272), ("ARV_GRANDE", 291)]:
    p(t, x, 0)
# Tela A: lago, rocha e cercas T.
p("LAGO", 22, 46)
p("ROCHA", 118, 58)
for x in (108, 124, 140):
    p("CERCA_T", x, 96)
p("FLOR_AMARELA", 100, 70)
p("TUFO_A", 8, 100); p("TUFO_A", 96, 40); p("TUFO_B", 60, 118)
# Tela B: pomar.
p("ARV_MACA", 196, 44); p("ARV_MACA", 254, 62)
p("ARBUSTO", 176, 104); p("ARBUSTO", 292, 112)
p("FLOR_ROSA", 236, 100); p("TUFO_C", 214, 124); p("TUFO_A", 280, 52)
# Cerca do meio (com portao no centro) e do fundo.
for i in range(6):
    p("CERCA", i * 16, 150)
for i in range(13, 20):
    p("CERCA", i * 16, 150)
for i in range(20):
    if i not in (9, 10):
        p("CERCA", i * 16, 272)
# Tela C: campo de cogumelos.
p("COGUMELOS", 22, 196); p("COGUMELO_ROXO", 64, 226); p("FLOR_ROSA", 110, 190)
p("ARBUSTO", 100, 232); p("ROCHA", 26, 246); p("TUFO_B", 70, 176); p("TUFO_C", 130, 252)
# Tela D: galinheiro (cercas acima e abaixo da area das galinhas).
for i in range(11, 20):
    p("CERCA", i * 16, 184)
p("FLOR_AMARELA", 290, 232); p("TUFO_A", 200, 262)

# Chao ordenado primeiro (flag chao=1), depois por posicao: gera a lista estavel.
OBJ.sort(key=lambda o: (0 if TIPOS[o[0]][4] else 1, o[2] + TIPOS[o[0]][3], o[1]))


def header():
    nomes = list(TIPOS)
    s = ["/* GERADO por tools/gerar_previa_mundo.py - nao editar a mao. */",
         "#ifndef PREVIA_MUNDO_H", "#define PREVIA_MUNDO_H",
         "#define MUNDO_W %d" % W, "#define MUNDO_H %d" % H,
         "#define CHAVE_R %d" % CHAVE[0], "#define CHAVE_G %d" % CHAVE[1], "#define CHAVE_B %d" % CHAVE[2],
         "typedef struct { short sx,sy,w,h; unsigned char chao; short cx,cy,cw,ch; } MundoTipo;",
         "typedef struct { unsigned char tipo; short x,y; } MundoObj;",
         "static const MundoTipo mundo_tipos[]={"]
    for n in nomes:
        sx, sy, w, h, chao, sol = TIPOS[n]
        c = sol or (0, 0, 0, 0)
        s.append("    {%d,%d,%d,%d,%d,%d,%d,%d,%d}, /* %s */" % (sx, sy, w, h, chao, *c, n))
    s.append("};")
    s.append("static const MundoObj mundo_objetos[]={")
    for t, x, y in OBJ:
        s.append("    {%d,%d,%d}," % (nomes.index(t), x, y))
    s.append("};")
    s.append("#define MUNDO_NOBJ (int)(sizeof(mundo_objetos)/sizeof(mundo_objetos[0]))")
    s.append("#endif")
    return "\n".join(s) + "\n"


def render(path):
    from PIL import Image
    src = Image.open("ui/preview/scene.png").convert("RGBA")
    mundo = Image.new("RGBA", (W, H), CHAVE + (255,))
    for t, x, y in OBJ:
        sx, sy, w, h, _, _ = TIPOS[t]
        c = src.crop((sx, sy, sx + w, sy + h))
        px = c.load()
        for j in range(h):
            for i in range(w):
                if px[i, j][:3] == CHAVE:
                    px[i, j] = (0, 0, 0, 0)
        mundo.alpha_composite(c, (x, y))
    mundo.save(path)


if __name__ == "__main__":
    open("previa_mundo.h", "w").write(header())
    if "--png" in sys.argv:
        render(sys.argv[sys.argv.index("--png") + 1])
