#pragma once

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include "scene.h"

// Regras do jogo. Nada aqui depende de janela nem de OpenGL, o que permite
// testar as regras sem abrir o jogo (veja testes/testes.cpp).

// =========================
// Tipos
// =========================

// O que o jogador pede em um quadro
struct PlayerInput
{
    bool forward;
    bool backward;
    bool left;
    bool right;
    bool up;
    bool down;
    bool shoot;
    glm::vec4 view; // direção para onde a câmera aponta
};

// Limites de um modelo, medidos ao carregar o arquivo .obj
struct ModelBounds
{
    glm::vec3 max;
    glm::vec3 min;
};

struct Game
{
    Scene scene;
    Player player;
    ModelBounds asteroidBounds;
    ModelBounds cowBounds;
    float time;             // segundos de partida, sem contar as pausas
    float lastAsteroidTime; // instante da partida em que surgiu o último asteroide
    float lastCowTime;      // instante da partida em que a última vaca saiu de cena
    bool triggerReleased;   // só atira de novo depois de soltar o botão
};

// =========================
// Funções
// =========================

// Deixa o jogo pronto para uma partida nova
void resetGame(Game* game);

// Avança a partida em deltaT segundos
void updateGame(Game* game, const PlayerInput& input, float deltaT);
