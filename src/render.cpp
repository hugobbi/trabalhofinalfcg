#define _USE_MATH_DEFINES // M_PI não existe em todo compilador sem isto
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include <glad/glad.h>
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "collisions.h"
#include "matrices.h"
#include "meshes.h"
#include "models.h"
#include "render.h"
#include "shaders.h"
#include "textures.h"

#define CAMERA_DISTANCE 2.5f // da câmera look-at ao centro da Terra
#define CAMERA_CLEARANCE 0.7f // mais perto que isto, um asteroide taparia a tela
#define LASER_RADIUS 0.01f
#define LASER_OFFSET 0.07f   // de onde os feixes saem, ao lado e abaixo da câmera
#define EXPLOSION_PIECES 14

// =========================
// Shaders
// =========================

static GLuint g_program_id = 0;

// Variáveis enviadas aos shaders. Veja "shader_vertex.glsl" e "shader_fragment.glsl".
static GLint g_model_uniform;
static GLint g_view_uniform;
static GLint g_projection_uniform;
static GLint g_object_id_uniform;
static GLint g_bbox_min_uniform;
static GLint g_bbox_max_uniform;
static GLint g_progress_uniform;

// Cada textura ocupa a unidade da GPU com o número da sua linha nesta tabela
struct TextureFile
{
    const char* uniform; // nome da variável em "shader_vertex.glsl" ou "shader_fragment.glsl"
    const char* filename;
};

static const TextureFile g_textures[] = {
    { "earth_day",    "data/earth/tc-earth_daymap_surface.jpg" },
    { "earth_night",  "data/earth/tc-earth_nightmap_citylights.gif" },
    { "earth_clouds", "data/earth/2k_earth_clouds.jpg" },
    { "skybox",       "data/skybox/8k_stars_milky_way.jpg" },
    { "asteroid",     "data/asteroids/2k_haumea_fictional.jpg" },
    { "cow",          "data/cow/aguaviva.jpg" },
};

static const GLuint g_num_textures = sizeof(g_textures) / sizeof(g_textures[0]);

void LoadShaders()
{
    const GLuint program_id = LoadGpuProgram("src/shader_vertex.glsl", "src/shader_fragment.glsl");
    if (program_id == 0)
    {
        // Com o jogo aberto, continua com os shaders que já funcionavam
        if (g_program_id == 0)
        {
            std::exit(EXIT_FAILURE);
        }
        return;
    }

    // glDeleteProgram() ignora o zero da primeira vez
    glDeleteProgram(g_program_id);
    g_program_id = program_id;

    g_model_uniform      = glGetUniformLocation(g_program_id, "model");
    g_view_uniform       = glGetUniformLocation(g_program_id, "view");
    g_projection_uniform = glGetUniformLocation(g_program_id, "projection");
    g_object_id_uniform  = glGetUniformLocation(g_program_id, "object_id");
    g_bbox_min_uniform   = glGetUniformLocation(g_program_id, "bbox_min");
    g_bbox_max_uniform   = glGetUniformLocation(g_program_id, "bbox_max");
    g_progress_uniform   = glGetUniformLocation(g_program_id, "progress");

    glUseProgram(g_program_id);
    for (GLuint i = 0; i < g_num_textures; ++i)
    {
        glUniform1i(glGetUniformLocation(g_program_id, g_textures[i].uniform), i);
    }
    glUseProgram(0);
    printf("Shaders carregados.\n");
}

// =========================
// Modelos
// =========================

static Mesh g_sphere; // a Terra e os feixes
static Mesh g_cube;   // o céu
static Mesh g_asteroid;
static Mesh g_cow;

static Mesh LoadMesh(const char* filename)
{
    ObjModel model = LoadObjModel(filename);
    ComputeNormals(&model);
    return UploadMesh(model);
}

ModelBounds AsteroidBounds()
{
    return g_asteroid.bounds;
}

ModelBounds CowBounds()
{
    return g_cow.bounds;
}

void LoadGraphics()
{
    LoadShaders();
    for (GLuint i = 0; i < g_num_textures; ++i)
    {
        LoadTextureImage(g_textures[i].filename, i);
    }

    g_sphere   = UploadMesh(CreateSphere(96, 48));
    g_cube     = LoadMesh("data/3d_models/cubemap.obj");
    g_asteroid = LoadMesh("data/3d_models/asteroid.obj");
    g_cow      = LoadMesh("data/3d_models/cow.obj");

    // Z-buffer, o antialiasing pedido na criação da janela e Backface Culling
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
}

// Desenha um modelo com a matriz de modelagem dada. O object_id diz aos shaders
// qual textura e qual iluminação usar.
static void DrawObject(const Mesh& mesh, int object_id, const glm::mat4& model)
{
    const glm::vec3& min = mesh.bounds.min;
    const glm::vec3& max = mesh.bounds.max;
    glUniformMatrix4fv(g_model_uniform, 1, GL_FALSE, glm::value_ptr(model));
    glUniform1i(g_object_id_uniform, object_id);
    glUniform4f(g_bbox_min_uniform, min.x, min.y, min.z, 1.0f);
    glUniform4f(g_bbox_max_uniform, max.x, max.y, max.z, 1.0f);
    DrawMesh(mesh);
}

// =========================
// Câmera
// =========================

// A câmera é livre só durante a partida
static bool FreeCamera(const Game& game, const Screen& screen)
{
    return screen.started && game.player.state;
}

struct Camera
{
    glm::vec4 position;
    glm::vec4 view; // direção para onde aponta
};

// Câmera livre, nos olhos do jogador, ou look-at, em volta da Terra
static Camera CurrentCamera(const Game& game, const Screen& screen, float now)
{
    Camera camera;
    if (FreeCamera(game, screen))
    {
        camera.position = game.player.geometry.position;
        camera.view = game.player.direction;
        return camera;
    }

    // Na tela inicial, a câmera gira sozinha e fica mais afastada. No fim de
    // jogo, quem gira é o mouse.
    float theta = screen.started ? screen.cameraTheta : 0.05f * now;
    float phi   = screen.started ? screen.cameraPhi : 0.25f;
    float r     = screen.started ? CAMERA_DISTANCE : 1.5f * CAMERA_DISTANCE;
    float y = r*sin(phi);
    float z = r*cos(phi)*cos(theta);
    float x = r*cos(phi)*sin(theta);

    camera.position = glm::vec4(x, y, z, 1.0f);
    glm::vec4 look_at = game.scene.earth.geometry.position;

    // Na tela inicial, mira à esquerda da Terra para abrir espaço ao texto
    if (!screen.started)
    {
        glm::vec4 right = crossproduct(look_at - camera.position, WORLD_UP);
        look_at += -1.3f * right / norm(right);
    }

    camera.view = look_at - camera.position;
    return camera;
}

static glm::mat4 ViewMatrix(const Camera& camera)
{
    return Matrix_Camera_View(camera.position, camera.view, WORLD_UP);
}

static glm::mat4 ProjectionMatrix(float ratio)
{
    const float nearplane = -0.01f;
    const float farplane = -25.0f;
    const float field_of_view = M_PI / 3.0f;
    return Matrix_Perspective(field_of_view, ratio, nearplane, farplane);
}

glm::mat4 SceneToScreen(const Game& game, const Screen& screen, float ratio, float now)
{
    return ProjectionMatrix(ratio) * ViewMatrix(CurrentCamera(game, screen, now));
}

// =========================
// Cena
// =========================

// Matriz que leva um modelo da origem até a posição dada
static glm::mat4 TranslateTo(const glm::vec4& position)
{
    return Matrix_Translate(position.x, position.y, position.z);
}

// Um cubo em volta da câmera, desenhado antes de tudo e sem profundidade
static void DrawSky(const Game& game, const Screen& screen)
{
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    if (FreeCamera(game, screen))
    {
        DrawObject(g_cube, CUBEMAP, TranslateTo(game.player.geometry.position) * Matrix_Scale(10.0f, 10.0f, 10.0f));
    }
    else
    {
        DrawObject(g_cube, CUBEMAP, Matrix_Scale(5.0f, 5.0f, 5.0f));
    }
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

static void DrawEarth(const Earth& earth, float now)
{
    DrawObject(g_sphere, earth.obj_id, TranslateTo(earth.geometry.position)
                                     * Matrix_Rotate_Z(0.6f)
                                     * Matrix_Rotate_X(0.2f)
                                     * Matrix_Rotate_Y(now * 0.01f));
}

// Brilho em volta da Terra: a face de dentro de uma esfera um pouco maior, que
// se soma ao céu atrás dela
static void DrawAtmosphere(const Earth& earth)
{
    const float radius = 1.05f * earth.geometry.radius;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glCullFace(GL_FRONT);
    DrawObject(g_sphere, ATMOSPHERE, TranslateTo(earth.geometry.position) * Matrix_Scale(radius, radius, radius));
    glCullFace(GL_BACK);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// Dois feixes, um de cada lado da nave, que se encontram onde o tiro parou. São
// esferas esticadas, finas nas pontas.
static void DrawLaser(const Laser& laser, const Player& player)
{
    const glm::mat4 ship = Matrix_Align_X(player.direction, WORLD_UP);
    for (float side = -1.0f; side <= 1.0f; side += 2.0f)
    {
        const glm::vec4 start = player.geometry.position + ship * glm::vec4(0.0f, -LASER_OFFSET, side*LASER_OFFSET, 0.0f);
        const glm::vec4 beam = laser.end - start;
        DrawObject(g_sphere, LASER, TranslateTo(start + 0.5f*beam)
                                  * Matrix_Align_X(beam, WORLD_UP)
                                  * Matrix_Scale(0.5f*norm(beam), LASER_RADIUS, LASER_RADIUS));
    }
}

static void DrawAsteroid(const Asteroid& asteroid, float now)
{
    DrawObject(g_asteroid, asteroid.obj_id, TranslateTo(asteroid.geometry.position)
                                          * Matrix_Rotate_X(asteroid.initialSpin + now * asteroid.spin.x)
                                          * Matrix_Rotate_Y(asteroid.initialSpin + now * asteroid.spin.y)
                                          * Matrix_Rotate_Z(asteroid.initialSpin + now * asteroid.spin.z));
}

static void DrawCow(const Cow& cow)
{
    DrawObject(g_cow, cow.obj_id, TranslateTo(cow.geometry.position) * calculateCowOrientation(cow));
}

// Pedaços que se espalham em todas as direções, freando, até sumir. A posição de
// cada um depende só da idade da explosão, então não é preciso guardá-los.
static void DrawPieces(const Explosion& explosion)
{
    const float progress = explosion.age / explosion.duration;
    const float distance = explosion.size * (1.0f - (1.0f - progress)*(1.0f - progress));
    const float scale = 0.6f * explosion.size * (1.0f - progress);

    for (int i = 0; i < EXPLOSION_PIECES; ++i)
    {
        // Espiral que distribui os pedaços por igual em uma esfera
        const float y = 1.0f - 2.0f*(i + 0.5f)/EXPLOSION_PIECES;
        const float radius = std::sqrt(1.0f - y*y);
        const float angle = 2.4f*i;
        const glm::vec4 direction = glm::vec4(radius*std::cos(angle), y, radius*std::sin(angle), 0.0f);

        // Uns vão mais longe que outros
        const float reach = 0.5f + 0.5f*(i % 3)/2.0f;
        const float spin = 6.0f*explosion.age + i;
        DrawObject(g_asteroid, explosion.piece_id, TranslateTo(explosion.position + distance*reach*direction)
                                                 * Matrix_Rotate_X(spin)
                                                 * Matrix_Rotate_Y(spin)
                                                 * Matrix_Scale(scale, scale, scale));
    }
}

// Clarão que cresce e se apaga. A cor se soma à do que está atrás.
static void DrawFlash(const Explosion& explosion)
{
    const float progress = explosion.age / explosion.duration;
    const float radius = 0.6f * explosion.size * std::sqrt(progress);
    glUniform1f(g_progress_uniform, progress);
    DrawObject(g_sphere, EXPLOSION, TranslateTo(explosion.position) * Matrix_Scale(radius, radius, radius));
}

// Vale para o jogo rodando, pausado ou encerrado. Com o jogo pausado, os
// asteroides não andam, mas ainda giram.
void DrawScene(const Game& game, const Screen& screen, float ratio, float now)
{
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(g_program_id);

    const Camera camera = CurrentCamera(game, screen, now);
    const glm::mat4 view = ViewMatrix(camera);
    const glm::mat4 projection = ProjectionMatrix(ratio);
    glUniformMatrix4fv(g_view_uniform, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(g_projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

    DrawSky(game, screen);
    DrawEarth(game.scene.earth, now);
    DrawAtmosphere(game.scene.earth);
    for (const Asteroid& asteroid : game.scene.asteroids)
    {
        if (FreeCamera(game, screen) || calculateDistanceBetweenPoints(asteroid.geometry.position, camera.position) > CAMERA_CLEARANCE)
        {
            DrawAsteroid(asteroid, now);
        }
    }
    for (const Cow& cow : game.scene.cows)
    {
        DrawCow(cow);
    }
    for (const Explosion& explosion : game.scene.explosions)
    {
        DrawPieces(explosion);
    }

    // Feixes e clarões são transparentes: vêm depois de tudo, somam a sua cor à
    // do que está atrás e não escondem nada
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (const Laser& laser : game.scene.lasers)
    {
        glUniform1f(g_progress_uniform, laser.age / LASER_DURATION);
        DrawLaser(laser, game.player);
    }
    for (const Explosion& explosion : game.scene.explosions)
    {
        DrawFlash(explosion);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
