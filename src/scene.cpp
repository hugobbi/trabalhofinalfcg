#include <cmath>

#include "matrices.h"
#include "scene.h"

// =========================
// Criação dos objetos
// =========================

// Cria lasers
void createLaser(Scene* scene, Player player)
{
    Laser laser;
    laser.geometry.position = player.geometry.position;
    laser.geometry_collision.initialPosition = player.geometry.position;
    laser.geometry_collision.direction = glm::normalize(player.direction);
    laser.geometry.radius = LASER_RADIUS;
    laser.speed = LASER_SPEED;
    laser.obj_id = LASER;
    scene->lasers.push_back(laser);
}

// Gerador de asteroides
void createAsteroid(Scene* scene, glm::vec4 position, glm::vec3 bboxmax, glm::vec3 bboxmin, float speed)
{
    Asteroid asteroid;
    asteroid.geometry.position = position;
    asteroid.direction = glm::normalize(ORIGIN - position);
    asteroid.obj_id = ASTEROID;
    asteroid.speed = speed;
    asteroid.spin = glm::vec3(0.0f, 0.0f, 0.0f);
    asteroid.initialSpin = 0.0f;
    asteroid.geometry.bboxmax = glm::vec4(bboxmax, 1);
    asteroid.geometry.bboxmin = glm::vec4(bboxmin, 1);
    scene->asteroids.push_back(asteroid);
}

// Gerador de vacas
void createCow(Scene* scene, glm::vec3 bboxmax, glm::vec3 bboxmin, float z_rand)
{
    Cow cow;
    cow.halfSize = 0.5f * (bboxmax - bboxmin);
    cow.obj_id = COW;
    cow.speed = COW_SPEED;
    cow.t = 0;

    cow.bezierPoints[0] = glm::vec4(X_DIST,    Y_DIST,     z_rand, 1);
    cow.bezierPoints[1] = glm::vec4(X_DIST-5, -1.2*Y_DIST, z_rand, 1);
    cow.bezierPoints[2] = glm::vec4(X_DIST-15, Y_DIST,     z_rand, 1);
    cow.bezierPoints[3] = glm::vec4(0,         0,          1,      1);
    placeCow(&cow);

    scene->cows.push_back(cow);
}

void createExplosion(Scene* scene, glm::vec4 position, float size, float duration, int piece_id)
{
    Explosion explosion;
    explosion.position = position;
    explosion.size = size;
    explosion.age = 0.0f;
    explosion.duration = duration;
    explosion.piece_id = piece_id;
    scene->explosions.push_back(explosion);
}

// =========================
// Curva de Bézier
// =========================

// calcula pontos da curva de Bézier cúbica
glm::vec4 calculateCowPositionBezier(Cow cow)
{
    glm::vec4 c12 = cow.bezierPoints[0] + cow.t*(cow.bezierPoints[1] - cow.bezierPoints[0]);
    glm::vec4 c23 = cow.bezierPoints[1] + cow.t*(cow.bezierPoints[2] - cow.bezierPoints[1]);
    glm::vec4 c34 = cow.bezierPoints[2] + cow.t*(cow.bezierPoints[3] - cow.bezierPoints[2]);

    glm::vec4 c123 = c12 + cow.t*(c23 - c12);
    glm::vec4 c234 = c23 + cow.t*(c34 - c23);

    glm::vec4 c = c123 + cow.t*(c234 - c123);

    return c;
}

// derivada da curva: a direção em que a vaca anda naquele instante
static glm::vec4 calculateCowDirection(const Cow& cow)
{
    const glm::vec4* p = cow.bezierPoints;
    const float t = cow.t, s = 1.0f - t;
    const glm::vec4 derivative = 3*s*s*(p[1] - p[0]) + 6*s*t*(p[2] - p[1]) + 3*t*t*(p[3] - p[2]);
    return derivative / norm(derivative);
}

glm::mat4 calculateCowOrientation(const Cow& cow)
{
    // O focinho do modelo aponta para +X e o dorso para +Y. Montamos uma base
    // em que +X é a direção do movimento.
    const glm::vec4 world_up = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    const glm::vec4 x = calculateCowDirection(cow);
    glm::vec4 z = crossproduct(x, world_up);
    z = z / norm(z);
    const glm::vec4 y = crossproduct(z, x);

    return Matrix(
        x.x  , y.x  , z.x  , 0.0f ,
        x.y  , y.y  , z.y  , 0.0f ,
        x.z  , y.z  , z.z  , 0.0f ,
        0.0f , 0.0f , 0.0f , 1.0f
    );
}

void placeCow(Cow* cow)
{
    cow->geometry.position = calculateCowPositionBezier(*cow);

    // Uma caixa virada cabe em outra, alinhada aos eixos: a soma de quanto cada
    // lado dela avança em cada eixo
    const glm::mat4 rotation = calculateCowOrientation(*cow);
    for (int axis = 0; axis < 3; ++axis)
    {
        cow->geometry.bboxmax[axis] = std::fabs(rotation[0][axis]) * cow->halfSize.x
                                    + std::fabs(rotation[1][axis]) * cow->halfSize.y
                                    + std::fabs(rotation[2][axis]) * cow->halfSize.z;
    }
    cow->geometry.bboxmin = -cow->geometry.bboxmax;
}

// =========================
// Fim de jogo
// =========================

// Encerra a partida. Só o primeiro motivo vale, porque a simulação continua
// rodando ao fundo depois do fim de jogo.
void endGame(Player* player, GameOver reason)
{
    if (player->gameOver == GameOver::None)
    {
        player->gameOver = reason;
    }
    player->state = false;
}
