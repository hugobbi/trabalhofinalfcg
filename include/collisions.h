// caixa-esfera: jogador, asteroide e vaca com a Terra
// caixa-caixa: asteroide e vaca com o jogador
// raio-caixa: laser com asteroide e vaca (o tiro acerta na hora)
// raio-esfera: laser com a Terra
#pragma once

#include <glm/vec4.hpp>
#include "scene.h"

float calculateDistanceBetweenPoints(glm::vec4 point1, glm::vec4 point2);
bool rectangleSphereCollision(AABB rectangle, Sphere sphere);
bool rectangleRectangleCollision(AABB rectangle1, AABB rectangle2);
bool playerCollision(Player* player, Scene scene, bool gamePaused);
bool rayRectangleCollision(Ray ray, AABB rectangle);
bool raySphereCollision(const Ray& ray, const Sphere& sphere);
