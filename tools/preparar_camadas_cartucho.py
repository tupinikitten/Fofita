#!/usr/bin/env python3
"""Prepara as camadas dos cartuchos a partir das imagens originais.

Uso:  python3 tools/preparar_camadas_cartucho.py nes  <pasta com cartridge_back e cartridge_chipset>
      python3 tools/preparar_camadas_cartucho.py <gba|snes|n64|nds> <pasta com cartridge_chipset>
      python3 tools/preparar_camadas_cartucho.py medir <molde.png> <x> <y>

Regras do motor (cartridge_visual.c): base, verso e placa ficam na mesma pasta
e TEM de ter o tamanho exato do molde. A placa e recortada pela silhueta do
verso e posicionada no fundo do cartucho (contatos junto a abertura). Nenhuma
cor e alterada. Para os consoles que ja tem verso do tamanho do molde (todos
menos o NES) so a placa e regravada.

"medir" calcula a etiqueta: parte de um ponto (x, y) dentro da area dela e
preenche a regiao de luminancia igual, imprimindo off_x, off_y, label_w,
label_h e o raio estimado dos cantos para console_registry.c. Cuidado: a
regiao pode vazar para areas vizinhas de mesmo tom (ex.: SNES); confira o
resultado olhando o molde. O raio medido pela area superestima o do registro
(GBC: 22 medido, 19 no registro); use cerca de 85%.
"""
import sys
from pathlib import Path
from PIL import Image, ImageChops

# --- NES -----------------------------------------------------------------
NES_CANVAS = (730, 835)
# Caixa util da base (alfa) no canvas 730x835.
NES_CAIXA = (24, 30, 713, 795)
# Encaixe do chipset em coordenadas do verso original (888x1000), medido no
# editor: caixa da imagem inteira do chipset (1376x768).
NES_CHIP_X0, NES_CHIP_Y0 = -16.0, 483.0
NES_CHIP_SX, NES_CHIP_SY = 0.6716, 0.7640

def abrir(caminho):
    return Image.open(caminho).convert("RGBA")


def colar_recortado(canvas_size, camada, destino, verso):
    """Cola 'camada' (ja na escala final) em 'destino' (x, y) e apaga o que
    ficar fora do alfa do verso."""
    saida = Image.new("RGBA", canvas_size, (0, 0, 0, 0))
    saida.alpha_composite(camada, (int(destino[0]), int(destino[1])))
    a = ImageChops.multiply(saida.getchannel("A"), verso.getchannel("A"))
    saida.putalpha(a)
    return saida


def preparar_nes(origem, destino):
    verso0 = abrir(origem / "cartridge_back.png")
    chip0 = abrir(origem / "cartridge_chipset.png")
    x0, y0, x1, y1 = NES_CAIXA
    cw, ch = x1 - x0, y1 - y0
    # Verso: ocupa exatamente a caixa util da base (mesma silhueta).
    verso_r = verso0.resize((cw, ch), Image.LANCZOS)
    verso = Image.new("RGBA", NES_CANVAS, (0, 0, 0, 0))
    verso.alpha_composite(verso_r, (x0, y0))
    # Chipset: coordenadas do verso original -> canvas.
    kx, ky = cw / verso0.width, ch / verso0.height
    larg = round(chip0.width * NES_CHIP_SX * kx)
    alt = round(chip0.height * NES_CHIP_SY * ky)
    chip_r = chip0.resize((larg, alt), Image.LANCZOS)
    pos = (x0 + NES_CHIP_X0 * kx, y0 + NES_CHIP_Y0 * ky)
    chip = colar_recortado(NES_CANVAS, chip_r, (round(pos[0]), round(pos[1])), verso)
    destino.mkdir(parents=True, exist_ok=True)
    verso.save(destino / "cartridge_back.png", optimize=True)
    chip.save(destino / "cartridge_chipset.png", optimize=True)


# --- demais consoles ----------------------------------------------------
# Placa (chipset) posta sobre o verso, sem mexer em base nem verso: escala
# aplicada ao PNG original, centro_x e base_y em pixels do canvas e se referem
# a caixa visivel da placa (contatos dourados na base). A placa fica sempre no
# FUNDO do cartucho, com os contatos junto a abertura; nunca centralizada.
PLACAS = {
    # GBA: recorte do topo (x=260,5) sob o pino do verso (x=303,5); o fundo do
    # recorte (y=48) alinhado ao fundo do pino (y=72).
    "gba": dict(canvas=(598, 326), escala=1.0, centro_x=304.5, base_y=324.0),
    # SNES: medido na referencia "ref snes.png" (placa no fundo, contatos a
    # ~14 px da borda, centrada).
    "snes": dict(canvas=(699, 456), escala=1.015, centro_x=349.5, base_y=442.0),
    # N64: a placa original (633x246) e mais larga que a carcaca; escala para
    # caber entre as paredes e contatos junto a abertura de baixo.
    "n64": dict(canvas=(494, 321), escala=0.78, centro_x=247.0, base_y=311.0),
    # NDS: placa de 286x316 ampliada para cobrir a area da etiqueta; contatos
    # na borda de baixo, como no cartucho real.
    "nds": dict(canvas=(588, 625), escala=1.6, centro_x=294.0, base_y=621.0),
}


def caixa_visivel(img):
    return img.getchannel("A").point(lambda v: 255 if v > 128 else 0).getbbox()


def preparar_placa(console, origem, destino):
    cfg = PLACAS[console]
    verso = abrir(destino / "cartridge_back.png")
    if verso.size != cfg["canvas"]:
        raise SystemExit(f"verso de {console}: {verso.size}, esperado {cfg['canvas']}")
    nome = next(n for n in ("cartridge_chipset.png",) if (origem / n).exists())
    chip0 = abrir(origem / nome)
    e = cfg["escala"]
    chip = chip0.resize((round(chip0.width * e), round(chip0.height * e)), Image.LANCZOS)
    x0, y0, x1, y1 = caixa_visivel(chip)
    pos = (round(cfg["centro_x"] - (x0 + x1) / 2), round(cfg["base_y"] - y1))
    saida = colar_recortado(cfg["canvas"], chip, pos, verso)
    saida.save(destino / "cartridge_chipset.png", optimize=True)


def medir(caminho, x, y, tolerancia=6):
    """Regiao de luminancia igual (+-tolerancia) a partir de (x, y)."""
    from collections import deque
    import math
    im = abrir(caminho)
    w, h = im.size
    px = im.load()

    def luma(p):
        return 0.2126 * p[0] + 0.7152 * p[1] + 0.0722 * p[2]

    ref = luma(px[x, y])
    dentro = [[False] * w for _ in range(h)]
    visto = [[False] * w for _ in range(h)]
    fila = deque([(x, y)])
    visto[y][x] = True
    while fila:
        cx, cy = fila.popleft()
        p = px[cx, cy]
        if p[3] <= 200 or abs(luma(p) - ref) > tolerancia:
            continue
        dentro[cy][cx] = True
        for nx, ny in ((cx + 1, cy), (cx - 1, cy), (cx, cy + 1), (cx, cy - 1)):
            if 0 <= nx < w and 0 <= ny < h and not visto[ny][nx]:
                visto[ny][nx] = True
                fila.append((nx, ny))
    xs = [i for r in dentro for i, v in enumerate(r) if v]
    ys = [j for j, r in enumerate(dentro) if any(r)]
    x0, x1, y0, y1 = min(xs), max(xs) + 1, min(ys), max(ys) + 1
    # Buracos (um detalhe impresso na etiqueta) contam como parte dela.
    for j in range(y0, y1):
        linha = [i for i in range(x0, x1) if dentro[j][i]]
        for i in range(min(linha), max(linha) + 1):
            dentro[j][i] = True
    q = min(40, x1 - x0, y1 - y0)
    raios = {}
    for nome, (qx, qy) in {"sup_esq": (x0, y0), "sup_dir": (x1 - q, y0),
                           "inf_esq": (x0, y1 - q), "inf_dir": (x1 - q, y1 - q)}.items():
        faltam = sum(not dentro[j][i] for j in range(qy, qy + q) for i in range(qx, qx + q))
        raios[nome] = round(math.sqrt(faltam / (1 - math.pi / 4)), 1)
    print(f"off_x={x0} off_y={y0} label_w={x1 - x0} label_h={y1 - y0}")
    print("raio medido por canto:", raios)


def main():
    if len(sys.argv) == 5 and sys.argv[1] == "medir":
        medir(sys.argv[2], int(sys.argv[3]), int(sys.argv[4]))
        return
    if len(sys.argv) != 3 or sys.argv[1] not in ("nes", *PLACAS):
        raise SystemExit(__doc__)
    console, origem = sys.argv[1], Path(sys.argv[2])
    raiz = Path(__file__).resolve().parent.parent
    destino = raiz / "assets" / console / "body"
    if console == "nes":
        preparar_nes(origem, destino)
    else:
        preparar_placa(console, origem, destino)
    print("camadas gravadas em", destino)


if __name__ == "__main__":
    main()
