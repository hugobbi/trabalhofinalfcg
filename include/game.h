#pragma once

#include <cstddef>

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include "scene.h"

// Regras do jogo. Nada aqui depende de janela nem de OpenGL, o que permite
// testar as regras sem abrir o jogo (veja testes/regras.cpp).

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

// A partida tem fases cada vez mais difíceis
#define NUM_PHASES 5
#define PHASE_DURATION 30 // segundos

struct Phase
{
    float asteroidInterval; // segundos entre um asteroide e o próximo
    float asteroidSpeed;
};

// O que aconteceu na última chamada de updateGame(). Quem usa são os sons.
struct GameEvents
{
    bool shot;
    bool emptyShot; // tentou atirar sem munição
    bool asteroidDestroyed;
    bool cowAppeared;
    bool cowDestroyed;
    bool earthHit;  // a Terra perdeu uma vida
    bool phaseStarted;
    bool ended;     // a partida acabou. O motivo está em player.gameOver.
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
    float lastRechargeTime; // instante da partida em que a munição começou a recarregar
    float lastHitTime;      // instante da partida do último acerto
    float lastImpactTime;   // instante da partida em que a Terra foi atingida
    bool triggerReleased;   // só atira de novo depois de soltar o botão
    GameEvents events;
};

// =========================
// Funções
// =========================

// Deixa o jogo pronto para uma partida nova
void resetGame(Game* game);

// Avança a partida em deltaT segundos
void updateGame(Game* game, const PlayerInput& input, float deltaT);

// O primeiro objeto na frente do jogador, que é o que um tiro atinge
enum class Target
{
    Nothing,
    Asteroid,
    Cow,
    Earth
};

struct Hit
{
    Target target;
    size_t index;    // posição na lista de asteroides ou de vacas
    glm::vec4 point; // onde o tiro para
};
Hit hitInSight(const Game& game);

// Quanto falta para ganhar um tiro, de 0 a 1, para quem está sem munição
float rechargeProgress(const Game& game);

// Número da fase atual, de 1 a NUM_PHASES
int currentPhase(const Game& game);

// Depois da última fase não surge mais nada. Falta destruir o que está a caminho.
bool phasesFinished(const Game& game);
