#include <algorithm>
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
// Fases
// =========================

static const Phase g_phases[NUM_PHASES] = {
    // intervalo, velocidade
    { 3.0f, 0.90f },
    { 2.4f, 1.00f },
    { 2.0f, 1.15f },
    { 1.6f, 1.30f },
    { 1.15f, 1.50f },
};

int currentPhase(const Game& game)
{
    return std::min(1 + (int)(game.time / PHASE_DURATION), NUM_PHASES);
}

bool phasesFinished(const Game& game)
{
    return game.time >= NUM_PHASES * PHASE_DURATION;
}

// Vence quem passa pela última fase e destrói o que ainda estava a caminho
static void checkVictory(Game* game)
{
    if (phasesFinished(*game) && game->scene.asteroids.empty() && game->scene.cows.empty())
    {
        endGame(&game->player, GameOver::Victory);
    }
}

// =========================
// Explosões
// =========================

// Algo atingiu a Terra perto do ponto dado: explode na superfície dela, que perde
// uma vida. Sem nenhuma, a partida acaba.
static void hitEarth(Game* game, const glm::vec4& position, int piece_id, GameOver reason)
{
    int& lives = game->scene.earth.lives;
    const Sphere& earth = game->scene.earth.geometry;
    const glm::vec4 outward = position - earth.position;
    const glm::vec4 surface = earth.position + outward * (earth.radius / norm(outward));
    createExplosion(&game->scene, surface, 0.9f, EARTH_EXPLOSION_DURATION, piece_id);

    // A simulação continua depois do fim de jogo, mas aí nada mais conta
    if (game->player.state)
    {
        lives--;
        game->lastImpactTime = game->time;
        game->events.earthHit = true;
        if (lives == 0)
        {
            endGame(&game->player, reason);
        }
    }
}

static void updateExplosions(Game* game, float deltaT)
{
    std::vector<Explosion>& explosions = game->scene.explosions;
    for (auto explosion = explosions.begin(); explosion != explosions.end(); )
    {
        explosion->age += deltaT;
        if (explosion->age >= explosion->duration)
        {
            explosion = explosions.erase(explosion);
        }
        else
        {
            explosion++;
        }
    }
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

// Quem fica sem munição ganha um tiro de cada vez, devagar. Sem isso, só
// restaria esperar o fim da partida.
static void rechargeAmmo(Game* game)
{
    if (game->player.ammo > 0)
    {
        game->lastRechargeTime = game->time;
    }
    else if (game->time - game->lastRechargeTime >= AMMO_RECHARGE)
    {
        game->player.ammo++;
    }
}

float rechargeProgress(const Game& game)
{
    return std::min((game.time - game.lastRechargeTime) / AMMO_RECHARGE, 1.0f);
}

// =========================
// Tiro
// =========================

// Distância até um alvo, com uma folga: basta que ele toque o vão da mira. A
// folga é um ângulo, então a caixa cresce mais quanto mais longe estiver.
static float targetDistance(const Ray& ray, AABB box)
{
    const float margin = AIM_TOLERANCE * calculateDistanceBetweenPoints(ray.initialPosition, box.position);
    box.bboxmax += margin;
    box.bboxmin -= margin;
    return rayRectangleDistance(ray, box);
}

Hit hitInSight(const Game& game)
{
    const Scene& scene = game.scene;
    Ray ray;
    ray.initialPosition = game.player.geometry.position;
    ray.direction = game.player.direction / norm(game.player.direction);

    Hit hit = {};
    float nearest = LASER_RANGE;
    for (size_t i = 0; i < scene.asteroids.size(); ++i)
    {
        const float distance = targetDistance(ray, scene.asteroids[i].geometry);
        if (distance < nearest)
        {
            nearest = distance;
            hit.target = Target::Asteroid;
            hit.index = i;
        }
    }
    for (size_t i = 0; i < scene.cows.size(); ++i)
    {
        const float distance = targetDistance(ray, scene.cows[i].geometry);
        if (distance < nearest)
        {
            nearest = distance;
            hit.target = Target::Cow;
            hit.index = i;
        }
    }
    const float earth_distance = raySphereDistance(ray, scene.earth.geometry);
    if (earth_distance < nearest)
    {
        nearest = earth_distance;
        hit.target = Target::Earth;
    }

    hit.point = ray.initialPosition + nearest*ray.direction;
    return hit;
}

// Recompensa por um acerto
static void reward(Game* game, int points, int ammo)
{
    game->lastHitTime = game->time;
    game->player.score += points * currentPhase(*game);
    game->player.ammo = std::min(game->player.ammo + ammo, MAX_AMMO);
}

static void destroyAsteroid(Game* game, size_t index)
{
    Scene& scene = game->scene;
    createExplosion(&scene, scene.asteroids[index].geometry.position, 0.7f, EXPLOSION_DURATION, ASTEROID);
    scene.asteroids.erase(scene.asteroids.begin() + index);
    game->player.asteroids_destroyed++;
    game->events.asteroidDestroyed = true;
    reward(game, ASTEROID_POINTS, AMMO_PER_ASTEROID);
}

static void destroyCow(Game* game, size_t index)
{
    Scene& scene = game->scene;
    createExplosion(&scene, scene.cows[index].geometry.position, 2.0f, EXPLOSION_DURATION, COW);
    scene.cows.erase(scene.cows.begin() + index);
    game->player.cows_destroyed++;
    game->events.cowDestroyed = true;
    reward(game, COW_POINTS, AMMO_PER_COW);
}

// O tiro acerta na hora e para no primeiro objeto do caminho
static void fire(Game* game)
{
    const Hit hit = hitInSight(*game);
    game->player.ammo--;
    game->events.shot = true;
    createLaser(&game->scene, hit.point);

    switch (hit.target)
    {
        case Target::Asteroid:
            destroyAsteroid(game, hit.index);
            break;
        case Target::Cow:
            destroyCow(game, hit.index);
            break;
        case Target::Earth:
            hitEarth(game, hit.point, ASTEROID, GameOver::EarthShot);
            break;
        case Target::Nothing:
            break;
    }
}

// Um tiro por clique, enquanto houver munição
static void shoot(Game* game, const PlayerInput& input)
{
    if (!input.shoot)
    {
        game->triggerReleased = true;
    }
    else if (game->triggerReleased && game->player.state)
    {
        game->triggerReleased = false;
        if (game->player.ammo > 0)
        {
            fire(game);
        }
        else
        {
            game->events.emptyShot = true;
        }
    }
}

static void updateLasers(Game* game, float deltaT)
{
    std::vector<Laser>& lasers = game->scene.lasers;
    for (auto laser = lasers.begin(); laser != lasers.end(); )
    {
        laser->age += deltaT;
        if (laser->age >= LASER_DURATION)
        {
            laser = lasers.erase(laser);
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

// Cria um asteroide de tempos em tempos, no ritmo da fase e até o limite da cena
static void spawnAsteroid(Game* game)
{
    const Phase& phase = g_phases[currentPhase(*game) - 1];
    if (game->time - game->lastAsteroidTime < phase.asteroidInterval
        || game->scene.asteroids.size() >= ASTEROID_MAX_NUM || phasesFinished(*game))
    {
        return;
    }

    float x = randomBetween(ASTEROID_X_MIN, ASTEROID_X_MAX);
    float y = randomBetween(ASTEROID_Y_MIN, ASTEROID_Y_MAX);
    glm::vec4 position = glm::vec4(x, y, ASTEROID_Z_MAX, 1.0f);
    createAsteroid(&game->scene, position, game->asteroidBounds.max, game->asteroidBounds.min, phase.asteroidSpeed);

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
            hitEarth(game, asteroid->geometry.position, ASTEROID, GameOver::EarthDestroyed);
            asteroid = scene.asteroids.erase(asteroid);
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
    if (game->time - game->lastCowTime < COW_INTERVAL || phasesFinished(*game))
    {
        return;
    }

    createCow(&game->scene, game->cowBounds.max, game->cowBounds.min, randomBetween(COW_Z_MIN, COW_Z_MAX));
    game->lastCowTime = game->time;
    game->events.cowAppeared = true;
}

static void updateCows(Game* game, float deltaT)
{
    Scene& scene = game->scene;

    for (auto cow = scene.cows.begin(); cow != scene.cows.end(); )
    {
        cow->t += cow->speed * deltaT;
        placeCow(&*cow);

        if (rectangleRectangleCollision(cow->geometry, game->player.geometry)) // vaca atinge jogador
        {
            endGame(&game->player, GameOver::PlayerHit);
        }

        if (rectangleSphereCollision(cow->geometry, scene.earth.geometry)) // vaca atinge Terra
        {
            hitEarth(game, cow->geometry.position, COW, GameOver::EarthDestroyed);
            cow = scene.cows.erase(cow);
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
    scene.explosions.clear();
    scene.earth.geometry.position = ORIGIN;
    scene.earth.geometry.radius = 1.0f;
    scene.earth.obj_id = EARTH;
    scene.earth.lives = EARTH_LIVES;

    Player& player = game->player;
    player.geometry.position = glm::vec4(-1.3f, 0.8f, 0.7f, 1.0f);
    player.geometry.bboxmax = glm::vec3(0.05f, 0.05f, 0.05f);
    player.geometry.bboxmin = -player.geometry.bboxmax;
    player.direction = glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);
    player.speed = PLAYER_SPEED;
    player.ammo = INITIAL_AMMO;
    player.asteroids_destroyed = 0;
    player.cows_destroyed = 0;
    player.score = 0;
    player.state = true;
    player.gameOver = GameOver::None;

    game->time = 0.0f;
    game->lastAsteroidTime = 0.0f;
    game->lastCowTime = 0.0f;
    game->lastRechargeTime = 0.0f;
    game->lastHitTime = -10.0f; // bem antes do começo
    game->lastImpactTime = -10.0f;
    game->triggerReleased = true;
    game->events = {};
}

// A simulação continua depois do fim de jogo, ao fundo da tela final
void updateGame(Game* game, const PlayerInput& input, float deltaT)
{
    const bool was_playing = game->player.state;
    const int last_phase = currentPhase(*game);
    const bool first_update = game->time == 0.0f;

    game->events = {};
    game->time += deltaT;

    if (game->player.state)
    {
        movePlayer(game, input, deltaT);
    }

    updateExplosions(game, deltaT);
    rechargeAmmo(game);
    updateLasers(game, deltaT);
    shoot(game, input);
    spawnAsteroid(game);
    updateAsteroids(game, deltaT);
    spawnCow(game);
    updateCows(game, deltaT);
    checkVictory(game);

    game->events.phaseStarted = was_playing && (first_update || currentPhase(*game) != last_phase);
    game->events.ended = was_playing && !game->player.state;
}
