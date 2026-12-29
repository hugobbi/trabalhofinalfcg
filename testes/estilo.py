# Confere o estilo dos nossos arquivos. Rode com: make checa
#   - todo if, else, for e while tem chaves
#   - sem tabulações nem espaços no fim da linha

import re
import subprocess
import sys

NOSSOS = r'^(src/.*\.(cpp|glsl)|testes/.*\.(cpp|h)|include/[^/]+\.h)$'
DE_FORA = {'include/dejavufont.h', 'include/miniaudio.h', 'include/stb_image.h', 'include/tiny_obj_loader.h'}


def sem_comentarios(texto):
    """Troca comentários e textos entre aspas por espaços, sem mudar as posições."""
    padrao = r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\''
    return re.sub(padrao, lambda m: re.sub(r'[^\n]', ' ', m.group()), texto, flags=re.S)


def fim_dos_parenteses(codigo, inicio):
    abertos = 0
    for i in range(inicio, len(codigo)):
        if codigo[i] == '(':
            abertos += 1
        elif codigo[i] == ')':
            abertos -= 1
            if abertos == 0:
                return i + 1
    return len(codigo)


def comandos_sem_chaves(texto):
    codigo = sem_comentarios(texto)
    for comando in re.finditer(r'(?<!#)\b(if|else|for|while)\b', codigo):
        resto = comando.end()
        if comando.group() != 'else':
            resto = fim_dos_parenteses(codigo, resto)
        corpo = codigo[resto:].lstrip()
        senao_se = comando.group() == 'else' and re.match(r'if\b', corpo)
        if not corpo.startswith('{') and not senao_se:
            yield codigo.count('\n', 0, comando.start()) + 1, comando.group() + ' sem chaves'


def espacos(texto):
    for numero, linha in enumerate(texto.split('\n'), 1):
        if '\t' in linha:
            yield numero, 'tabulação'
        if linha != linha.rstrip():
            yield numero, 'espaço no fim da linha'


arquivos = subprocess.check_output(['git', 'ls-files', '-co', '--exclude-standard']).decode().split('\n')
arquivos = [a for a in arquivos if re.match(NOSSOS, a) and a not in DE_FORA]
problemas = 0
for arquivo in arquivos:
    with open(arquivo, encoding='utf-8', newline='') as f:
        texto = f.read()
    for linha, problema in list(comandos_sem_chaves(texto)) + list(espacos(texto)):
        print('%s:%d: %s' % (arquivo, linha, problema))
        problemas += 1

print('Estilo: %d arquivos, %d problemas' % (len(arquivos), problemas))
sys.exit(1 if problemas else 0)
