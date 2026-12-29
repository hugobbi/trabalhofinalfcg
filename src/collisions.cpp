#include <cmath>
#include <algorithm>

#include <glm/vec4.hpp>
#include "collisions.h"
#include "scene.h"

// =========================
// Caixas e esferas
// =========================

float calculateDistanceBetweenPoints(glm::vec4 point1, glm::vec4 point2)
{
    return sqrt(pow(point2.x - point1.x, 2)
              + pow(point2.y - point1.y, 2)
              + pow(point2.z - point1.z, 2));
}

// detecta colisão entre caixa e esfera: compara o raio com a distância do centro
// da esfera ao ponto da caixa mais próximo dela
bool rectangleSphereCollision(AABB rectangle, Sphere sphere)
{
    float dx = std::max(std::fabs(rectangle.position.x - sphere.position.x) - rectangle.bboxmax.x, 0.0f);
    float dy = std::max(std::fabs(rectangle.position.y - sphere.position.y) - rectangle.bboxmax.y, 0.0f);
    float dz = std::max(std::fabs(rectangle.position.z - sphere.position.z) - rectangle.bboxmax.z, 0.0f);

    return dx*dx + dy*dy + dz*dz < sphere.radius*sphere.radius;
}

// detecta colisão entre duas caixas alinhadas aos eixos: elas se tocam quando
// se sobrepõem nos três eixos
bool rectangleRectangleCollision(AABB rectangle1, AABB rectangle2)
{
    float xDistance = std::fabs(rectangle1.position.x - rectangle2.position.x);
    float yDistance = std::fabs(rectangle1.position.y - rectangle2.position.y);
    float zDistance = std::fabs(rectangle1.position.z - rectangle2.position.z);

    return xDistance < rectangle1.bboxmax.x + rectangle2.bboxmax.x
        && yDistance < rectangle1.bboxmax.y + rectangle2.bboxmax.y
        && zDistance < rectangle1.bboxmax.z + rectangle2.bboxmax.z;
}

// =========================
// Raios
// =========================

// Em cada eixo, o raio fica entre as duas faces da caixa por um trecho. Ele passa
// pela caixa se os três trechos têm uma parte em comum.
// FONTE: https://www.scratchapixel.com/lessons/3d-basic-rendering/minimal-ray-tracer-rendering-simple-shapes/ray-box-intersection
float rayRectangleDistance(const Ray& ray, const AABB& rectangle)
{
    float enter = 0.0f;
    float exit = NO_HIT;
    for (int axis = 0; axis < 3; ++axis)
    {
        const float center = rectangle.position[axis] - ray.initialPosition[axis];
        const float t1 = (center + rectangle.bboxmin[axis]) / ray.direction[axis];
        const float t2 = (center + rectangle.bboxmax[axis]) / ray.direction[axis];
        enter = std::max(enter, std::min(t1, t2));
        exit = std::min(exit, std::max(t1, t2));
    }
    return enter <= exit ? enter : NO_HIT;
}

// O ponto do raio à distância t está na esfera quando t*t + 2*b*t + c = 0
float raySphereDistance(const Ray& ray, const Sphere& sphere)
{
    const glm::vec4 from_center = ray.initialPosition - sphere.position;
    const float b = glm::dot(from_center, ray.direction);
    const float c = glm::dot(from_center, from_center) - sphere.radius*sphere.radius;
    if (c <= 0.0f)
    {
        return 0.0f; // já começa dentro
    }

    const float discriminant = b*b - c;
    if (b >= 0.0f || discriminant < 0.0f)
    {
        return NO_HIT; // a esfera está para trás, ou o raio passa ao lado
    }
    return -b - std::sqrt(discriminant); // a menor das duas raízes é a entrada
}

// =========================
// Jogador
// =========================

// verifica se o jogador, na posição atual, encosta em algo
bool playerCollision(Player* player, const Scene& scene)
{
    // verifica colisão com asteroides
    for (const Asteroid& asteroid : scene.asteroids)
    {
        if (rectangleRectangleCollision(asteroid.geometry, player->geometry))
        {
            endGame(player, GameOver::PlayerHit);
            return true;
        }
    }

    // verifica colisão com Terra
    if (rectangleSphereCollision(player->geometry, scene.earth.geometry))
    {
        return true;
    }

    return false;
}
