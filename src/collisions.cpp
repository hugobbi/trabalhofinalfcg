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

// FONTE: https://www.scratchapixel.com/lessons/3d-basic-rendering/minimal-ray-tracer-rendering-simple-shapes/ray-box-intersection
bool rayRectangleCollision(Ray ray, AABB rectangle)
{
    glm::vec4 translationVector = rectangle.position - ORIGIN;
    glm::vec4 min = glm::vec4(rectangle.bboxmin, 1.0f) + translationVector;
    glm::vec4 max = glm::vec4(rectangle.bboxmax, 1.0f) + translationVector;

    float tmin = (min.x - ray.initialPosition.x) / ray.direction.x;
    float tmax = (max.x - ray.initialPosition.x) / ray.direction.x;

    if (tmin > tmax)
    {
        std::swap(tmin, tmax);
    }

    float tymin = (min.y - ray.initialPosition.y) / ray.direction.y;
    float tymax = (max.y - ray.initialPosition.y) / ray.direction.y;

    if (tymin > tymax)
    {
        std::swap(tymin, tymax);
    }

    if ((tmin > tymax) || (tymin > tmax))
    {
        return false;
    }

    if (tymin > tmin)
    {
        tmin = tymin;
    }

    if (tymax < tmax)
    {
        tmax = tymax;
    }

    float tzmin = (min.z - ray.initialPosition.z) / ray.direction.z;
    float tzmax = (max.z - ray.initialPosition.z) / ray.direction.z;

    if (tzmin > tzmax)
    {
        std::swap(tzmin, tzmax);
    }

    if ((tmin > tzmax) || (tzmin > tmax))
    {
        return false;
    }

    if (tzmin > tmin)
    {
        tmin = tzmin;
    }

    if (tzmax < tmax)
    {
        tmax = tzmax;
    }

    if (tmin < 0 && tmax < 0)
    {
        return false;
    }

    return true;
}

// intersecção raio esfera usando discriminante
bool raySphereCollision(const Ray& ray, const Sphere& sphere, glm::vec4* hit)
{
    // esfera atrás do raio
    glm::vec4 dirRaySphere = normalize(ray.initialPosition - sphere.position);
    if (glm::dot(dirRaySphere, ray.direction) >= 0)
    {
        return false;
    }

    float px = ray.initialPosition.x;
    float py = ray.initialPosition.y;
    float pz = ray.initialPosition.z;

    float dx = ray.direction.x;
    float dy = ray.direction.y;
    float dz = ray.direction.z;

    float r2 = sphere.radius*sphere.radius;
    float cx = sphere.position.x;
    float cy = sphere.position.y;
    float cz = sphere.position.z;

    float a = dx*dx + dy*dy + dz*dz;
    float b = 2*(dx*(px - cx) + dy*(py - cy) + dz*(pz - cz));
    float c = px*px - 2*cx*px + cx*cx + py*py - 2*cy*py + cy*cy + pz*pz - 2*cz*pz + cz*cz - r2;

    float discriminant = b*b - 4*a*c;
    if (discriminant < 0)
    {
        return false;
    }

    if (hit != nullptr)
    {
        // A menor das duas raízes é o ponto de entrada
        const float t = (-b - std::sqrt(discriminant)) / (2*a);
        *hit = ray.initialPosition + t*ray.direction;
    }
    return true;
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
