# Samuel, o Destruidor de Asteroides

Jogo em primeira pessoa, feito em C++ e OpenGL 3.3: defenda a Terra de asteroides e vacas espaciais.

![Partida em andamento: a Terra com lado de dia e de noite, asteroides marcados, uma vaca espacial e um tiro certeiro](docs/partida.jpg)

Trabalho final de Fundamentos de Computação Gráfica (INF01047), na UFRGS, entregue em outubro de 2022. O que mudou desde então está no [CHANGELOG](CHANGELOG).

## Como jogar

Asteroides vão em direção à Terra, e de tempos em tempos aparece também uma vaca, que segue uma curva. Destrua todos antes que cheguem. A partida tem 5 fases de 30 segundos, cada uma com mais asteroides e mais rápidos. Vence quem passa pelas 5.

A mira fecha e fica verde sobre um alvo, e vira um X vermelho sobre a Terra, onde não se deve atirar. O tiro acerta na hora e para no primeiro objeto do caminho.

Cantos marcam quem está a menos de 6 segundos da Terra, e ficam vermelhos a menos de 3. Quando o mais urgente está fora de vista, uma seta na borda mostra para que lado virar e quanto tempo falta.

A Terra aguenta dois impactos, e o terceiro a destrói. Um tiro **seu** nela também conta. Você perde se ela for destruída ou se algo atingir você.

| Alvo | Pontos | Munição |
|---|---|---|
| Asteroide | 10 vezes o número da fase | 2 tiros |
| Vaca | 50 vezes o número da fase | 5 tiros |

Você começa com 8 tiros e guarda até 20. Quem fica sem nenhum ganha um a cada 3 segundos. O recorde fica em `bin/recorde.txt`, e os ajustes, em `bin/ajustes.txt`.

![Tela inicial, com o objetivo, os controles e a Terra ao lado](docs/inicio.jpg)

| Entrada | Ação |
|---|---|
| Enter | Começar, continuar ou jogar de novo |
| Mouse | Olhar |
| Botão esquerdo | Atirar |
| W, A, S, D | Mover |
| Shift e Ctrl esquerdos | Subir e descer |
| P ou Esc | Pausar |
| M | Ligar ou desligar o som |
| Setas para os lados | Ajustar a sensibilidade do mouse |
| F | Tela cheia ou janela |
| H | Mostrar ou esconder os quadros por segundo |
| R | Recarregar os shaders |
| Esc, fora da partida ou na pausa | Sair |

A partida pausa sozinha quando você passa para outra janela.

## Compilar e rodar

**macOS** (a OpenGL já vem no sistema):

```bash
xcode-select --install
brew install glfw
make run
```

**Debian:**

```bash
sudo apt install build-essential libgl-dev libx11-dev libxrandr-dev \
                 libxinerama-dev libxcursor-dev libxxf86vm-dev
make run
```

**Fedora:**

```bash
sudo dnf install gcc-c++ make mesa-libGL-devel libX11-devel \
                 libXrandr-devel libXinerama-devel libXcursor-devel \
                 libXxf86vm-devel
make run
```

O jogo foi testado em um Mac com chip M2. Falta testar no Debian e no Fedora.

| Comando | O que faz |
|---|---|
| `make` | Compila |
| `make run` | Compila e abre o jogo |
| `make teste` | Testa regras, colisões, matrizes e modelos, sem abrir janela |
| `make checa` | Confere estilo, avisos do compilador e erros de memória |
| `make clean` | Apaga o que foi compilado |
| `make tarball` | Empacota o último commit em `dist/` |
| `make tarball-teste` | Empacota, extrai em outra pasta e compila lá |
| `make tag V=x.y.z.w` | Marca uma versão que já está no CHANGELOG |
| `make release` | Gera o tarball de uma versão marcada |

## Conceitos de computação gráfica

| Conceito | Onde aparece | Código |
|---|---|---|
| Câmera livre | Durante a partida | `RotateCamera`, em `main.cpp`, e `CurrentCamera`, em `render.cpp` |
| Câmera look-at | Tela inicial e fim de jogo | `CurrentCamera`, em `render.cpp` |
| Matrizes de modelagem, câmera e projeção | Tudo | `matrices.h` |
| Instâncias de um mesmo modelo | Asteroides e pedaços das explosões | `DrawAsteroid` e `DrawPieces`, em `render.cpp` |
| Iluminação difusa (Lambert) | Terra | `shader_fragment.glsl` |
| Blinn-Phong com interpolação de Phong | Asteroides | `shader_fragment.glsl` |
| Blinn-Phong com interpolação de Gouraud | Vaca | `shader_vertex.glsl` |
| Texturas com projeção esférica | Terra (dia, noite e nuvens), céu e asteroides | `shader_fragment.glsl` |
| Textura com projeção planar | Vaca | `shader_vertex.glsl` |
| Curva de Bézier cúbica | Trajetória da vaca | `calculateCowPositionBezier`, em `scene.cpp` |
| Derivada da curva e mudança de base | Vaca virada para onde anda | `calculateCowOrientation`, em `scene.cpp` |
| Intersecção caixa-esfera | Jogador, asteroide e vaca com a Terra | `collisions.cpp` |
| Intersecção caixa-caixa | Asteroide e vaca com o jogador | `collisions.cpp` |
| Intersecção raio-caixa | Tiro com asteroide e vaca | `collisions.cpp` |
| Intersecção raio-esfera | Tiro com a Terra | `collisions.cpp` |
| Transparência aditiva (blending) | Feixe do tiro, clarão das explosões e brilho em volta da Terra | `DrawLaser`, `DrawFlash` e `DrawAtmosphere`, em `render.cpp` |
| Projeção de um ponto da cena na tela | Marcas em volta de quem está perto da Terra | `Locate`, em `alerts.cpp` |
| Texto por campo de distância | Letras nítidas em qualquer tamanho | `textrendering.cpp` |
| Animação por tempo decorrido | Tudo que se move | `updateGame`, em `game.cpp` |

## Organização

```
src/main.cpp            laço principal: liga a entrada, as regras e o desenho
src/window.cpp          janela, teclado e mouse
src/game.cpp            regras do jogo, sem depender de janela nem de OpenGL
src/scene.cpp           criação dos objetos e curva de Bézier
src/collisions.cpp      testes de intersecção
src/threats.cpp         previsão de quem vai atingir a Terra
src/render.cpp          câmera e desenho da cena
src/hud.cpp             contadores, mensagens e tela inicial
src/crosshair.cpp       mira
src/alerts.cpp          avisos de quem está para atingir a Terra
src/shapes.cpp          formas planas por cima da cena
src/textrendering.cpp   texto na tela
src/utf8.cpp            leitura de textos com acentos
src/models.cpp          leitura dos .obj, esfera e normais
src/meshes.cpp          envio dos modelos para a placa de vídeo
src/textures.cpp        carregamento das imagens
src/shaders.cpp         compilação dos shaders
src/sound.cpp           música e efeitos
src/record.cpp          recorde de pontos
src/settings.cpp        sensibilidade do mouse e som, guardados entre partidas
src/files.cpp           caminho dos arquivos do projeto
src/*.glsl              shaders, lidos quando o jogo abre
testes/                 testes do que não depende de janela
data/                   modelos, texturas, sons e letras
include/, lib*/         cabeçalhos e bibliotecas de terceiros
```

## Autores

[Henrique Uhlmann Gobbi](https://github.com/hugobbi) e [Lucas C. Machado](https://github.com/lcmachado16).

## Créditos

- Código base e texturas de dia e noite da Terra: laboratórios da disciplina INF01047.
- Texturas do céu, das nuvens e dos asteroides: [Solar System Scope](https://www.solarsystemscope.com/textures/), licença [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- Música e efeitos: feitos para o jogo, sintetizados por `data/sons/gera_sons.py`.
- Letras: geradas por `data/fonte/gera_fonte.py` a partir da [DejaVu Sans Mono](https://dejavu-fonts.github.io/), com a licença em `data/fonte/LICENCA.txt`.
- Bibliotecas: [GLFW](https://www.glfw.org/), [glad](https://glad.dav1d.de/), [GLM](https://github.com/g-truc/glm), [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader), [stb_image](https://github.com/nothings/stb) e [miniaudio](https://miniaud.io/).
