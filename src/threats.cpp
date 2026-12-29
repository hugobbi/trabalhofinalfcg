#include <algorithm>

#include "collisions.h"
#include "threats.h"

#define COW_PATH_STEPS 100 // em quantos pontos a curva da vaca é examinada

static float averageRadius(const AABB& box)
{
    return (box.bboxmax.x + box.bboxmax.y + box.bboxmax.z) / 3.0f;
}

// O asteroide anda em linha reta, então basta dividir a distância pela velocidade
static float asteroidImpactTime(const Asteroid& asteroid, const Earth& earth)
{
    Ray path;
    path.initialPosition = asteroid.geometry.position;
    path.direction = asteroid.direction;
    return raySphereDistance(path, earth.geometry) / asteroid.speed;
}

// Percorre o resto da curva até a vaca encostar na Terra
static float cowImpactTime(Cow cow, const Earth& earth)
{
    const float start = cow.t;
    while (cow.t < 1.0f && !rectangleSphereCollision(cow.geometry, earth.geometry))
    {
        cow.t += 1.0f / COW_PATH_STEPS;
        placeCow(&cow);
    }
    return (cow.t - start) / cow.speed;
}

std::vector<Threat> findThreats(const Scene& scene)
{
    std::vector<Threat> threats;
    for (const Asteroid& asteroid : scene.asteroids)
    {
        threats.push_back({ asteroid.geometry.position, averageRadius(asteroid.geometry),
                            asteroidImpactTime(asteroid, scene.earth) });
    }
    for (const Cow& cow : scene.cows)
    {
        threats.push_back({ cow.geometry.position, averageRadius(cow.geometry),
                            cowImpactTime(cow, scene.earth) });
    }
    std::sort(threats.begin(), threats.end(), [](const Threat& a, const Threat& b)
    {
        return a.seconds < b.seconds;
    });
    return threats;
}
