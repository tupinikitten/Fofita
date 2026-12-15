#!/usr/bin/env python3
"""Prepara as camadas dos cartuchos NES e GBA a partir das imagens originais.

Uso:  python3 tools/preparar_camadas_cartucho.py nes <pasta_com_back_e_chipset>
      python3 tools/preparar_camadas_cartucho.py gba <pasta_com_base_back_e_chipset>
      python3 tools/preparar_camadas_cartucho.py medir <molde.png> <x> <y>

"medir" calcula a etiqueta: parte de um ponto (x, y) dentro da area da
etiqueta e preenche a regiao de cor igual, imprimindo off_x, off_y, label_w,
label_h e o raio estimado dos cantos para console_registry.c. O raio medido
pela area superestima um pouco o do registro (GBC: 22 medido, 19 no registro);
use cerca de 85% do valor impresso.

Regras do motor (cartridge_visual.c): back, chipset e base ficam na mesma
pasta e TEM de ter o tamanho exato do molde. Este script so redimensiona e
posiciona; nenhuma cor e alterada. O chipset e recortado pela silhueta do
verso, para nada aparecer fora da carcaca.

NES  (canvas 730x835): o verso (888x1000) e ajustado a caixa util da base;
     o chipset segue o encaixe aprovado pela usuaria (placa mais larga que
     alta, com os contatos saindo pela abertura de baixo).
GBA  (canvas 598x326): base e verso ja tem o tamanho do molde; o chipset
     (523x300) entra sem escala, com o recorte do topo sob o pino do verso.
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

# --- GBA -----------------------------------------------------------------
GBA_CANVAS = (598, 326)
# Centro do recorte do chipset (x=260,5) sob o pino do verso (x=303,5);
# fundo do recorte (y=48) alinhado ao fundo do pino (y=72).
GBA_CHIP_POS = (43, 24)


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
    # Verso: ocupa exatamente a caixa util da base.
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


def preparar_gba(origem, destino):
    base = abrir(origem / "cartridge_base.png")
    verso = abrir(origem / "cartridge_back.png")
    chip0 = abrir(origem / "cartridge_chipset.png")
    for nome, img in (("base", base), ("verso", verso)):
        if img.size != GBA_CANVAS:
            raise SystemExit(f"{nome} do GBA deve ter {GBA_CANVAS}, tem {img.size}")
    chip = colar_recortado(GBA_CANVAS, chip0, GBA_CHIP_POS, verso)
    destino.mkdir(parents=True, exist_ok=True)
    base.save(destino / "cartridge_base.png", optimize=True)
    verso.save(destino / "cartridge_back.png", optimize=True)
    chip.save(destino / "cartridge_chipset.png", optimize=True)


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
    if len(sys.argv) != 3 or sys.argv[1] not in ("nes", "gba"):
        raise SystemExit(__doc__)
    console, origem = sys.argv[1], Path(sys.argv[2])
    raiz = Path(__file__).resolve().parent.parent
    destino = raiz / "assets" / console / "body"
    (preparar_nes if console == "nes" else preparar_gba)(origem, destino)
    print("camadas gravadas em", destino)


if __name__ == "__main__":
    main()
