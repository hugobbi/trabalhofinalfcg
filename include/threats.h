#pragma once

#include <vector>

#include <glm/vec4.hpp>
#include "scene.h"

// Previsão do que vai atingir a Terra. Não muda nada na partida: serve para os
// alertas na tela.

struct Threat
{
    glm::vec4 position;
    float radius;  // tamanho médio, do centro para fora
    float seconds; // até atingir a Terra, se ninguém o destruir
};

// Tudo o que está a caminho, do mais urgente ao menos urgente
std::vector<Threat> findThreats(const Scene& scene);
