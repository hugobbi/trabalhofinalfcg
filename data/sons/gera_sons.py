# Gera todos os sons do jogo. Eles são sintetizados aqui, sem gravações.
#
#   python3 gera_sons.py
#
# Precisa do numpy e, para compactar a música, do ffmpeg. Para trocar um som,
# mude a função dele ou ponha outro arquivo com o mesmo nome.

import os
import subprocess
import wave

import numpy as np

TAXA = 22050  # amostras por segundo
PASTA = os.path.dirname(os.path.abspath(__file__))
sorteio = np.random.default_rng(2022)


# =========================
# Ferramentas
# =========================

def tempo(duracao):
    return np.arange(int(duracao * TAXA)) / TAXA


def oscilador(frequencia, forma='seno'):
    """Onda com frequência constante ou que varia a cada amostra."""
    fase = np.cumsum(np.asarray(frequencia, dtype=float)) / TAXA
    if forma == 'seno':
        return np.sin(2 * np.pi * fase)
    if forma == 'triangulo':
        return 2 * np.abs(2 * (fase % 1) - 1) - 1
    # Soma de harmônicos, para a dente de serra não ficar áspera
    maior = np.max(frequencia)
    harmonicos = range(1, min(24, int(0.45 * TAXA / maior)) + 1)
    return sum(np.sin(2 * np.pi * fase * k) / k for k in harmonicos) * 2 / np.pi


def passa_baixa(som, corte):
    """Filtro de um polo, com corte constante ou que varia a cada amostra."""
    a = 1 - np.exp(-2 * np.pi * np.broadcast_to(corte, som.shape) / TAXA)
    saida = np.empty_like(som)
    y = 0.0
    for i, x in enumerate(som):
        y += a[i] * (x - y)
        saida[i] = y
    return saida


def ressonador(som, centro, largura):
    """Deixa passar só uma faixa em volta de uma frequência."""
    r = np.exp(-np.pi * largura / TAXA)
    b1, b2 = 2 * r * np.cos(2 * np.pi * centro / TAXA), -r * r
    saida = np.empty_like(som)
    y1 = y2 = 0.0
    for i, x in enumerate(som):
        y = (1 - r) * x + b1 * y1 + b2 * y2
        saida[i] = y
        y1, y2 = y, y1
    return saida


def suaviza_pontas(som, segundos=0.005):
    """Sem isto, um som que começa ou acaba de repente dá um estalo."""
    n = int(segundos * TAXA)
    som = som.copy()
    som[:n] *= np.linspace(0, 1, n)
    som[-n:] *= np.linspace(1, 0, n)
    return som


def grava(nome, som, pico):
    som = som / np.max(np.abs(som)) * pico
    with wave.open(os.path.join(PASTA, nome), 'wb') as arquivo:
        arquivo.setnchannels(1)
        arquivo.setsampwidth(2)
        arquivo.setframerate(TAXA)
        arquivo.writeframes((som * 32767).astype('<i2').tobytes())


def nota(semitons):
    """Frequência de uma nota, contada em semitons a partir do lá de 440 Hz."""
    return 440 * 2 ** (semitons / 12)


# =========================
# Efeitos
# =========================

def laser():
    t = tempo(0.22)
    frequencia = 250 + 1700 * np.exp(-t * 18)
    som = oscilador(frequencia) + 0.35 * oscilador(2 * frequencia)
    return suaviza_pontas(som * np.exp(-t * 14))


def sem_municao():
    t = tempo(0.06)
    return suaviza_pontas(oscilador(np.full(t.shape, 180.0), 'serra') * np.exp(-t * 60), 0.002)


def explosao(duracao, corte, grave):
    t = tempo(duracao)
    queda = np.exp(-t * 5 / duracao)
    chiado = passa_baixa(sorteio.uniform(-1, 1, t.shape), 150 + corte * np.exp(-t * 6 / duracao))
    tranco = oscilador(grave * (0.4 + 0.6 * np.exp(-t * 12))) * np.exp(-t * 6 / duracao)
    return suaviza_pontas(np.tanh(3 * (2.2 * chiado + 0.9 * tranco) * queda), 0.002)


def impacto():
    """Algo atingiu a Terra: uma explosão grave e dois toques de alarme."""
    som = explosao(1.4, 1500, 75)
    som = som / np.max(np.abs(som))
    t = tempo(0.16)
    toque = suaviza_pontas(oscilador(np.full(t.shape, nota(3)), 'triangulo'))
    for inicio in (0.30, 0.55):
        i = int(inicio * TAXA)
        som[i:i + len(toque)] += 0.5 * toque
    return som


def vaca():
    t = tempo(1.3)
    p = t / t[-1]
    # A voz sobe um pouco e cai no fim
    frequencia = 150 + 35 * np.sin(np.pi * np.minimum(1, p * 1.4)) - 45 * p + 2 * np.sin(2 * np.pi * 5 * t)
    voz = oscilador(frequencia, 'serra') + 0.03 * sorteio.uniform(-1, 1, t.shape)
    # Começa com a boca fechada (mm) e abre (uu)
    fechada = ressonador(voz, 250, 90)
    aberta = 1.2 * ressonador(voz, 400, 110) + 0.7 * ressonador(voz, 850, 130) + 0.15 * ressonador(voz, 2300, 250)
    abertura = np.clip((p - 0.12) / 0.2, 0, 1) * np.clip((1 - p) / 0.25, 0, 1)
    volume = np.minimum(1, p / 0.08) * np.minimum(1, (1 - p) / 0.3)
    return suaviza_pontas((fechada * (1 - abertura) + aberta * abertura) * volume)


def melodia(notas, passo, cauda):
    """Toca uma nota depois da outra, cada uma com a sua cauda."""
    total = np.zeros(int((passo * len(notas) + cauda) * TAXA))
    for i, semitons in enumerate(notas):
        t = tempo(cauda)
        som = (oscilador(np.full(t.shape, nota(semitons)), 'triangulo') + 0.3 * oscilador(np.full(t.shape, nota(semitons + 12)))) * np.exp(-t * 6)
        inicio = int(i * passo * TAXA)
        total[inicio:inicio + len(som)] += suaviza_pontas(som)
    return total


# =========================
# Música
# =========================

def musica():
    """Dezesseis compassos que se repetem sem emenda: o fim de cada nota que
    passa do final continua no começo."""
    batida = 60 / 96
    total = int(16 * 4 * batida * TAXA)
    faixa = np.zeros(total)

    def toca(som, inicio, volume):
        posicoes = (int(inicio * TAXA) + np.arange(len(som))) % total
        np.add.at(faixa, posicoes, som * volume)

    # Lá menor, fá, dó e sol, dois compassos cada, duas vezes
    acordes = [(-24, [-12, -9, -5]), (-28, [-16, -12, -9]), (-21, [-9, -5, -2]), (-26, [-14, -10, -7])]
    for volta in range(2):
        for i, (baixo, acorde) in enumerate(acordes):
            inicio = (volta * 32 + i * 8) * batida

            # Fundo: o acorde inteiro, com entrada e saída lentas
            t = tempo(8 * batida + 1.5)
            volume = np.minimum(1, t / 1.5) * np.minimum(1, (t[-1] - t) / 1.5)
            fundo = sum(oscilador(np.full(t.shape, nota(n) * afina), 'serra') for n in acorde for afina in (0.997, 1.003))
            toca(passa_baixa(passa_baixa(fundo, 700), 700) * volume, inicio, 0.10)

            # Baixo: pulsa a cada meia batida
            for k in range(16):
                t = tempo(0.45)
                pulso = oscilador(np.full(t.shape, nota(baixo)), 'serra') * np.exp(-t * 9)
                toca(suaviza_pontas(passa_baixa(pulso, 420)), inicio + k * batida / 2, 0.55 if k % 2 == 0 else 0.35)

            # Dedilhado: as notas do acorde, uma por vez, com eco
            subida = [acorde[0], acorde[1], acorde[2], acorde[0] + 12, acorde[2], acorde[1]]
            for k in range(32):
                if volta == 0 and k % 4 == 3:
                    continue
                t = tempo(0.5)
                som = suaviza_pontas(oscilador(np.full(t.shape, nota(subida[k % 6] + 12)), 'triangulo') * np.exp(-t * 11))
                for eco in range(3):
                    toca(som, inicio + (k + 3 * eco) * batida / 4, 0.16 * 0.45 ** eco)

    return np.tanh(faixa * 1.1)


# =========================
# Gravação
# =========================

if __name__ == '__main__':
    grava('laser.wav', laser(), 0.5)
    grava('sem_municao.wav', sem_municao(), 0.35)
    grava('explosao.wav', explosao(0.9, 3000, 110), 0.8)
    grava('fim.wav', explosao(2.8, 1800, 70), 0.95)
    grava('vaca.wav', vaca(), 0.7)
    grava('fase.wav', melodia([0, 5, 9], 0.11, 0.6), 0.45)
    grava('vitoria.wav', melodia([-5, 0, 4, 7, 4, 7, 12], 0.14, 0.9), 0.6)
    grava('impacto.wav', impacto(), 0.85)

    grava('musica.wav', musica(), 0.6)
    os.chdir(PASTA)
    subprocess.check_call(['ffmpeg', '-v', 'error', '-y', '-i', 'musica.wav', '-compression_level', '12', 'musica.flac'])
    os.remove('musica.wav')
