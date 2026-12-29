#include <cstdlib>

#include "collisions.h"
#include "game.h"
#include "matrices.h"

// =========================
// Sorteio
// =========================

// Sorteia um número entre min e max
static float randomBetween(float min, float max)
{
    return min + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX) / (max - min));
}

// =========================
// Jogador
// =========================

// Move o jogador na direção das teclas pressionadas
static void movePlayer(Game* game, const PlayerInput& input, float deltaT)
{
    Player& player = game->player;
    player.direction = input.view;

    // Base da câmera livre
    const glm::vec4 world_up = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    glm::vec4 w = -input.view;
    glm::vec4 u = crossproduct(world_up, w);
    glm::vec4 v = crossproduct(w, u);

    w = w / norm(w);
    u = u / norm(u);
    v = v / norm(v);

    // Soma as direções das teclas pressionadas. Teclas opostas se anulam.
    const glm::vec4 movement = float(input.right - input.left) * u
                             + float(input.up - input.down) * v
                             + float(input.backward - input.forward) * w;

    if (norm(movement) > 0.0f)
    {
        glm::vec4 oldPosition = player.geometry.position;
        // Normaliza para a diagonal não ser mais rápida
        player.geometry.position += (movement / norm(movement)) * player.speed * deltaT;
        if (playerCollision(&player, game->scene))
        {
            player.geometry.position = oldPosition;
        }
    }
}

// Dispara um laser por clique, enquanto houver munição
static void shoot(Game* game, const PlayerInput& input)
{
    if (game->player.ammo <= 0)
    {
        return;
    }

    if (input.shoot && game->triggerReleased && game->player.state)
    {
        createLaser(&game->scene, game->player);
        game->player.ammo--;
        game->triggerReleased = false;
    }
    else if (!input.shoot)
    {
        game->triggerReleased = true;
    }
}

// =========================
// Laser
// =========================

static void updateLasers(Game* game, float deltaT)
{
    Scene& scene = game->scene;
    Player& player = game->player;

    for (auto laser = scene.lasers.begin(); laser != scene.lasers.end(); )
    {
        laser->geometry.position += laser->geometry_collision.direction * laser->speed * deltaT;

        for (auto asteroid = scene.asteroids.begin(); asteroid != scene.asteroids.end(); ) // laser atinge asteroide
        {
            if (rayRectangleCollision(laser->geometry_collision, asteroid->geometry))
            {
                asteroid = scene.asteroids.erase(asteroid);
                player.asteroids_destroyed++;
                player.ammo += AMMO_PER_ASTEROID;
            }
            else
            {
                asteroid++;
            }
        }

        for (auto cow = scene.cows.begin(); cow != scene.cows.end(); ) // laser atinge vaca
        {
            if (rayRectangleCollision(laser->geometry_collision, cow->geometry))
            {
                cow = scene.cows.erase(cow);
                player.cows_destroyed++;
            }
            else
            {
                cow++;
            }
        }

        if (raySphereCollision(laser->geometry_collision, scene.earth.geometry)) // laser acerta Terra
        {
            endGame(&player, GameOver::EarthShot);
        }

        // remove lasers que saíram do mapa
        if (calculateDistanceBetweenPoints(ORIGIN, laser->geometry.position) > LASER_MAX_RANGE)
        {
            laser = scene.lasers.erase(laser);
        }
        else
        {
            laser++;
        }
    }
}

// =========================
// Asteroides
// =========================

// Cria um asteroide a cada ASTEROID_INTERVAL segundos, até o limite da cena
static void spawnAsteroid(Game* game)
{
    if (game->time - game->lastAsteroidTime < ASTEROID_INTERVAL || game->scene.asteroids.size() >= ASTEROID_MAX_NUM)
    {
        return;
    }

    float x = randomBetween(ASTEROID_X_MIN, ASTEROID_X_MAX);
    float y = randomBetween(ASTEROID_Y_MIN, ASTEROID_Y_MAX);
    glm::vec4 position = glm::vec4(x, y, ASTEROID_Z_MAX, 1.0f);
    createAsteroid(&game->scene, position, game->asteroidBounds.max, game->asteroidBounds.min);

    // Cada asteroide gira do seu jeito. Só muda o desenho, não a colisão.
    Asteroid& asteroid = game->scene.asteroids.back();
    asteroid.spin.x = randomBetween(-ASTEROID_MAX_SPIN, ASTEROID_MAX_SPIN);
    asteroid.spin.y = randomBetween(-ASTEROID_MAX_SPIN, ASTEROID_MAX_SPIN);
    asteroid.spin.z = randomBetween(-ASTEROID_MAX_SPIN, ASTEROID_MAX_SPIN);
    asteroid.initialSpin = randomBetween(0.0f, 6.28f);

    game->lastAsteroidTime = game->time;
}

static void updateAsteroids(Game* game, float deltaT)
{
    Scene& scene = game->scene;

    for (auto asteroid = scene.asteroids.begin(); asteroid != scene.asteroids.end(); )
    {
        asteroid->geometry.position += asteroid->direction * asteroid->speed * deltaT;

        if (rectangleRectangleCollision(asteroid->geometry, game->player.geometry)) // asteroide atinge jogador
        {
            endGame(&game->player, GameOver::PlayerHit);
        }

        if (rectangleSphereCollision(asteroid->geometry, scene.earth.geometry)) // asteroide atinge Terra
        {
            asteroid = scene.asteroids.erase(asteroid);
            endGame(&game->player, GameOver::EarthDestroyed);
        }
        else
        {
            asteroid++;
        }
    }
}

// =========================
// Vacas
// =========================

// Cria uma vaca COW_INTERVAL segundos depois de a anterior sair de cena
static void spawnCow(Game* game)
{
    if (!game->scene.cows.empty())
    {
        game->lastCowTime = game->time;
        return;
    }
    if (game->time - game->lastCowTime < COW_INTERVAL)
    {
        return;
    }

    createCow(&game->scene, game->cowBounds.max, game->cowBounds.min, randomBetween(COW_Z_MIN, COW_Z_MAX));
    game->lastCowTime = game->time;
}

static void updateCows(Game* game, float deltaT)
{
    Scene& scene = game->scene;

    for (auto cow = scene.cows.begin(); cow != scene.cows.end(); )
    {
        cow->t += cow->speed * deltaT;
        cow->geometry.position = calculateCowPositionBezier(*cow);

        if (rectangleRectangleCollision(cow->geometry, game->player.geometry)) // vaca atinge jogador
        {
            endGame(&game->player, GameOver::PlayerHit);
        }

        if (rectangleSphereCollision(cow->geometry, scene.earth.geometry)) // vaca atinge Terra
        {
            cow = scene.cows.erase(cow);
            endGame(&game->player, GameOver::EarthDestroyed);
        }
        else
        {
            cow++;
        }
    }
}

// =========================
// Partida
// =========================

void resetGame(Game* game)
{
    Scene& scene = game->scene;
    scene.asteroids.clear();
    scene.lasers.clear();
    scene.cows.clear();
    scene.earth.geometry.position = ORIGIN;
    scene.earth.geometry.radius = 1.0f;
    scene.earth.obj_id = EARTH;

    Player& player = game->player;
    player.geometry.position = glm::vec4(-1.3f, 0.8f, 0.7f, 1.0f);
    player.geometry.bboxmax = glm::vec3(0.05f, 0.05f, 0.05f);
    player.geometry.bboxmin = -player.geometry.bboxmax;
    player.direction = glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);
    player.speed = PLAYER_SPEED;
    player.ammo = INITIAL_AMMO;
    player.asteroids_destroyed = 0;
    player.cows_destroyed = 0;
    player.state = true;
    player.gameOver = GameOver::None;

    game->time = 0.0f;
    game->lastAsteroidTime = 0.0f;
    game->lastCowTime = 0.0f;
    game->triggerReleased = true;
}

// A simulação continua depois do fim de jogo, ao fundo da tela final
void updateGame(Game* game, const PlayerInput& input, float deltaT)
{
    game->time += deltaT;

    if (game->player.state)
    {
        movePlayer(game, input, deltaT);
    }

    shoot(game, input);
    updateLasers(game, deltaT);
    spawnAsteroid(game);
    updateAsteroids(game, deltaT);
    spawnCow(game);
    updateCows(game, deltaT);
}
