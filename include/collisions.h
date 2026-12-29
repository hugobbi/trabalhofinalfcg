// caixa-esfera: jogador, asteroide e vaca com a Terra
// caixa-caixa: asteroide e vaca com o jogador
// raio-caixa: tiro com asteroide e vaca
// raio-esfera: tiro com a Terra
#pragma once

#include <cmath>

#include <glm/vec4.hpp>
#include "scene.h"

float calculateDistanceBetweenPoints(glm::vec4 point1, glm::vec4 point2);
bool rectangleSphereCollision(AABB rectangle, Sphere sphere);
bool rectangleRectangleCollision(AABB rectangle1, AABB rectangle2);
bool playerCollision(Player* player, const Scene& scene);

// Distância do começo do raio até onde ele entra no objeto: zero para quem já
// está dentro, e NO_HIT quando ele não passa pelo objeto. A direção do raio deve
// ter tamanho 1.
#define NO_HIT INFINITY
float rayRectangleDistance(const Ray& ray, const AABB& rectangle);
float raySphereDistance(const Ray& ray, const Sphere& sphere);
