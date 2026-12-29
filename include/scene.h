#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <vector>

// =========================
// Identificadores dos objetos
// =========================

// Identificadores dos objetos. Os mesmos números estão em shader_fragment.glsl.
#define EARTH 0
#define CUBEMAP 2
#define ASTEROID 3
#define LASER 4
#define COW 5
#define EXPLOSION 6
#define ATMOSPHERE 7

// =========================
// Medidas e regras
// =========================

#define ORIGIN glm::vec4(0.0f, 0.0f, 0.0f, 1.0f)
#define WORLD_UP glm::vec4(0.0f, 1.0f, 0.0f, 0.0f) // para onde fica o "céu"

#define ASTEROID_X_MIN 0
#define ASTEROID_X_MAX 10
#define ASTEROID_Y_MIN 0
#define ASTEROID_Y_MAX 10
#define ASTEROID_Z_MAX 15

#define ASTEROID_MAX_NUM 20
#define ASTEROID_POINTS 10 // multiplicados pelo número da fase

#define EARTH_LIVES 3 // impactos até a Terra ser destruída

#define X_DIST 20
#define Y_DIST 10
#define COW_Z_MAX 10
#define COW_Z_MIN 0
#define COW_POINTS 50 // multiplicados pelo número da fase

#define LASER_RANGE 30.0f    // até onde o tiro alcança
#define AIM_TOLERANCE 0.008f // folga da pontaria, em radianos: o vão no centro da mira
#define LASER_DURATION 0.15f // segundos em que o feixe aparece

#define PLAYER_SPEED 0.5
#define INITIAL_AMMO 8
#define MAX_AMMO 20
#define AMMO_PER_ASTEROID 2
#define AMMO_PER_COW 5
#define AMMO_RECHARGE 3 // segundos para ganhar um tiro quando a munição acaba
#define COW_SPEED 0.05
#define COW_INTERVAL 15 // segundos entre uma vaca e a próxima

#define EXPLOSION_DURATION 0.8f       // segundos
#define EARTH_EXPLOSION_DURATION 2.5f // na Terra é mais lenta

#define ASTEROID_MAX_SPIN 0.8 // radianos por segundo

// =========================
// Geometria
// =========================

struct Sphere
{
    glm::vec4 position;
    float radius;
};

struct Ray
{
    glm::vec4 initialPosition;
    glm::vec4 direction;
};

// Caixa alinhada aos eixos (axis-aligned bounding box) e centrada em position.
// Os testes de colisão usam bboxmax como metade do tamanho em cada eixo.
// O nome não pode ser Rectangle: é uma função da API do Windows.
struct AABB
{
    glm::vec4 position;
    glm::vec3 bboxmax;
    glm::vec3 bboxmin;
};

// =========================
// Objetos da cena
// =========================

struct Earth
{
    Sphere geometry;
    int obj_id;
    int lives; // impactos que ela ainda aguenta
};

// Motivo do fim de jogo
enum class GameOver
{
    None,           // partida em andamento
    Victory,        // passou por todas as fases
    EarthDestroyed, // a última vida da Terra se foi com um asteroide ou uma vaca
    EarthShot,      // ... ou com um tiro do jogador
    PlayerHit       // asteroide ou vaca atingiu o jogador
};

struct Player
{
    AABB geometry;
    glm::vec4 direction;
    bool state; // true enquanto o jogador está vivo
    GameOver gameOver;
    int cows_destroyed;
    int asteroids_destroyed;
    int score;
    float speed;
    int ammo;
};

// O feixe de um tiro. Só existe para ser visto: o acerto é decidido no disparo.
struct Laser
{
    glm::vec4 end; // onde o tiro parou
    float age;     // segundos desde o disparo
};

struct Asteroid
{
    AABB geometry;
    glm::vec4 direction;
    glm::vec3 spin;    // velocidade de rotação em cada eixo, em radianos por segundo
    float initialSpin; // ângulo de partida, em radianos
    int obj_id;
    float speed;
};

struct Cow
{
    AABB geometry;
    glm::vec3 halfSize; // metade do tamanho do modelo, sem rotação
    int obj_id;
    float speed;
    float t;
    glm::vec4 bezierPoints[4];
};

// Um clarão e pedaços que se espalham. Só existe para ser vista: não atinge nada.
struct Explosion
{
    glm::vec4 position;
    float size;     // até onde os pedaços chegam
    float age;      // segundos desde o começo
    float duration;
    int piece_id;   // aparência dos pedaços: ASTEROID ou COW
};

struct Scene
{
    std::vector<Asteroid> asteroids;
    std::vector<Laser> lasers;
    std::vector<Cow> cows;
    std::vector<Explosion> explosions;
    Earth earth;
};

// =========================
// Funções
// =========================

void createLaser(Scene* scene, glm::vec4 end);
void createAsteroid(Scene* scene, glm::vec4 position, glm::vec3 bboxmax, glm::vec3 bboxmin, float speed);
void createCow(Scene* scene, glm::vec3 bboxmax, glm::vec3 bboxmin, float z_rand);
void createExplosion(Scene* scene, glm::vec4 position, float size, float duration, int piece_id);
glm::vec4 calculateCowPositionBezier(Cow cow);

// Rotação que vira a vaca para onde ela anda, com as patas para baixo
glm::mat4 calculateCowOrientation(const Cow& cow);

// Atualiza a posição da vaca e a caixa que a envolve já virada
void placeCow(Cow* cow);

void endGame(Player* player, GameOver reason);
