# Gera a imagem com as letras do jogo a partir da fonte DejaVu Sans Mono.
#
#   python3 gera_fonte.py [caminho do DejaVuSansMono.ttf]
#
# Precisa do numpy, do scipy e do Pillow. O jogo só usa a imagem pronta, então
# isto só é necessário para trocar de fonte.
#
# Cada ponto da imagem não diz se está dentro da letra, e sim a que distância
# ele fica do contorno dela. Com isso, o shader desenha letras nítidas em
# qualquer tamanho: https://en.wikipedia.org/wiki/Signed_distance_function

import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import distance_transform_edt

# Estas medidas também estão em src/textrendering.cpp
TAMANHO = 48         # da fonte, em pixels
CELULA = (40, 72)    # espaço de cada letra na imagem, com a folga em volta
LINHA_DE_BASE = 54   # do topo da célula até onde as letras se apoiam
ALCANCE = 5          # distância máxima guardada, em pixels
COLUNAS, LINHAS = 16, 12

AMPLIACAO = 8        # as letras são medidas neste tamanho e depois reduzidas
PASTA = os.path.dirname(os.path.abspath(__file__))
CAMINHOS = [
    '/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf',            # Debian
    '/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono.ttf',     # Fedora
    os.path.expanduser('~/Library/Fonts/DejaVuSansMono.ttf'),         # macOS
]


def letras():
    """ASCII, um quadrado para o que a fonte não tem, e os acentos do Latin-1."""
    return [chr(c) for c in range(32, 127)] + ['\u25a1'] + [chr(c) for c in range(160, 256)]


def desenha(letra, fonte):
    """Uma célula, de 0 (longe, por fora) a 1 (longe, por dentro)."""
    largura, altura = CELULA[0]*AMPLIACAO, CELULA[1]*AMPLIACAO
    imagem = Image.new('L', (largura, altura), 0)
    x = (largura - fonte.getlength(letra)) / 2
    ImageDraw.Draw(imagem).text((x, LINHA_DE_BASE*AMPLIACAO), letra, font=fonte, fill=255, anchor='ls')

    dentro = np.asarray(imagem) >= 128
    distancia = distance_transform_edt(dentro) - distance_transform_edt(~dentro)
    if not dentro.any():
        distancia = np.full((altura, largura), -np.inf)
    distancia = np.clip(distancia / (AMPLIACAO*ALCANCE), -1, 1)

    # Cada pixel fica com a média do quadrado que ele cobre
    blocos = distancia.reshape(CELULA[1], AMPLIACAO, CELULA[0], AMPLIACAO)
    return 0.5 + 0.5*blocos.mean(axis=(1, 3))


def main():
    caminho = sys.argv[1] if len(sys.argv) > 1 else next(filter(os.path.exists, CAMINHOS), None)
    if caminho is None:
        sys.exit('Fonte não encontrada. Passe o caminho do DejaVuSansMono.ttf.')

    fonte = ImageFont.truetype(caminho, TAMANHO*AMPLIACAO)
    atlas = np.zeros((LINHAS*CELULA[1], COLUNAS*CELULA[0]))
    for i, letra in enumerate(letras()):
        linha, coluna = i // COLUNAS, i % COLUNAS
        atlas[linha*CELULA[1]:(linha + 1)*CELULA[1], coluna*CELULA[0]:(coluna + 1)*CELULA[0]] = desenha(letra, fonte)

    saida = os.path.join(PASTA, 'letras.png')
    Image.fromarray(np.round(255*atlas).astype(np.uint8)).save(saida, optimize=True)
    print('%s: %d letras, %d KB' % (saida, len(letras()), os.path.getsize(saida) // 1024))
    print('avanço de cada letra: %.4f do tamanho da fonte' % (fonte.getlength('M') / (TAMANHO*AMPLIACAO)))


if __name__ == '__main__':
    main()
