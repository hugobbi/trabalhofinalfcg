#pragma once

#include <glm/mat4x4.hpp>

#include "game.h"
#include "settings.h"

// Desenho da cena: Terra, asteroides, vaca, laser e céu. O que aparece por cima
// dela está em hud.cpp.

// O que a tela mostra além da partida
struct Screen
{
    bool started;      // false enquanto a tela inicial está aberta
    bool paused;
    bool showInfo;     // quadros por segundo no canto
    Settings settings;
    float cameraTheta; // ângulo da câmera no plano ZX, em relação ao eixo Z
    float cameraPhi;   // ângulo da câmera em relação ao plano ZX
    int record;
    bool newRecord;    // a última partida bateu o recorde
};

// Carrega shaders, texturas e modelos. Chame uma vez, depois de abrir a janela.
void LoadGraphics();

// Lê os shaders de novo, para testar mudanças neles com o jogo aberto. Se os
// novos tiverem erro, mostra no terminal e continua com os anteriores.
void LoadShaders();

// Tamanho dos modelos, que as regras usam nas colisões
ModelBounds AsteroidBounds();
ModelBounds CowBounds();

// Desenha a cena. "ratio" é a largura da janela dividida pela altura, e "now"
// são os segundos desde que o programa abriu.
void DrawScene(const Game& game, const Screen& screen, float ratio, float now);

// Matriz que leva um ponto da cena para a tela, a mesma conta dos shaders. Os
// avisos por cima da cena a usam para saber onde cada objeto aparece.
glm::mat4 SceneToScreen(const Game& game, const Screen& screen, float ratio, float now);
