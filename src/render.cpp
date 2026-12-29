#define _USE_MATH_DEFINES // M_PI não existe em todo compilador sem isto
#include <cmath>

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
#define CROSSHAIR_SIZE 5     // em pixels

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

// Cada textura ocupa a unidade da GPU com o número da sua linha nesta tabela
struct TextureFile
{
    const char* uniform; // nome da variável em "shader_vertex.glsl" ou "shader_fragment.glsl"
    const char* filename;
};

static const TextureFile g_textures[] = {
    { "earth_day",    "../../data/earth/tc-earth_daymap_surface.jpg" },
    { "earth_night",  "../../data/earth/tc-earth_nightmap_citylights.gif" },
    { "earth_clouds", "../../data/earth/2k_earth_clouds.jpg" },
    { "skybox",       "../../data/skybox/8k_stars_milky_way.jpg" },
    { "asteroid",     "../../data/asteroids/2k_haumea_fictional.jpg" },
    { "cow",          "../../data/cow/aguaviva.jpg" },
};

static const GLuint g_num_textures = sizeof(g_textures) / sizeof(g_textures[0]);

void LoadShaders()
{
    // glDeleteProgram() ignora o zero da primeira vez
    glDeleteProgram(g_program_id);
    g_program_id = LoadGpuProgram("../../src/shader_vertex.glsl", "../../src/shader_fragment.glsl");

    g_model_uniform      = glGetUniformLocation(g_program_id, "model");
    g_view_uniform       = glGetUniformLocation(g_program_id, "view");
    g_projection_uniform = glGetUniformLocation(g_program_id, "projection");
    g_object_id_uniform  = glGetUniformLocation(g_program_id, "object_id");
    g_bbox_min_uniform   = glGetUniformLocation(g_program_id, "bbox_min");
    g_bbox_max_uniform   = glGetUniformLocation(g_program_id, "bbox_max");

    glUseProgram(g_program_id);
    for (GLuint i = 0; i < g_num_textures; ++i)
    {
        glUniform1i(glGetUniformLocation(g_program_id, g_textures[i].uniform), i);
    }
    glUseProgram(0);
}

// =========================
// Modelos
// =========================

static Mesh g_sphere; // a Terra e os lasers
static Mesh g_cube;   // o céu
static Mesh g_asteroid;
static Mesh g_cow;
static Mesh g_square; // a mira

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
    g_square   = UploadMesh(CreateSquare());
    g_cube     = LoadMesh("../../data/3d_models/cubemap.obj");
    g_asteroid = LoadMesh("../../data/3d_models/asteroid.obj");
    g_cow      = LoadMesh("../../data/3d_models/cow.obj");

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

// Câmera livre, nos olhos do jogador, ou look-at, em volta da Terra
static glm::mat4 CameraView(const Game& game, const Screen& screen, float now)
{
    const glm::vec4 world_up = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f); // para onde fica o "céu"

    if (FreeCamera(game, screen))
    {
        return Matrix_Camera_View(game.player.geometry.position, game.player.direction, world_up);
    }

    // Na tela inicial, a câmera gira sozinha e fica mais afastada. No fim de
    // jogo, quem gira é o mouse.
    float theta = screen.started ? screen.cameraTheta : 0.05f * now;
    float phi   = screen.started ? screen.cameraPhi : 0.25f;
    float r     = screen.started ? CAMERA_DISTANCE : 1.5f * CAMERA_DISTANCE;
    float y = r*sin(phi);
    float z = r*cos(phi)*cos(theta);
    float x = r*cos(phi)*sin(theta);

    glm::vec4 camera_position = glm::vec4(x, y, z, 1.0f);
    glm::vec4 look_at = game.scene.earth.geometry.position;

    // Na tela inicial, mira à esquerda da Terra para abrir espaço ao texto
    if (!screen.started)
    {
        glm::vec4 right = crossproduct(look_at - camera_position, world_up);
        look_at += -1.3f * right / norm(right);
    }

    return Matrix_Camera_View(camera_position, look_at - camera_position, world_up);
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

static void DrawLaser(const Laser& laser, const Player& player)
{
    // Só a uma certa distância, para o tiro não aparecer dentro da câmera
    if (calculateDistanceBetweenPoints(laser.geometry.position, player.geometry.position) < LASER_RENDER_THRESHOLD)
    {
        return;
    }

    float radius = laser.geometry.radius;
    DrawObject(g_sphere, laser.obj_id, TranslateTo(laser.geometry.position) * Matrix_Scale(radius, radius, radius));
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
    DrawObject(g_cow, cow.obj_id, TranslateTo(cow.geometry.position) * Matrix_Rotate_Y(M_PI));
}

// Vale para o jogo rodando, pausado ou encerrado. Com o jogo pausado, os
// asteroides não andam, mas ainda giram.
void DrawScene(const Game& game, const Screen& screen, float ratio, float now)
{
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(g_program_id);

    const float nearplane = -0.01f;
    const float farplane = -25.0f;
    const float field_of_view = M_PI / 3.0f;
    glm::mat4 view = CameraView(game, screen, now);
    glm::mat4 projection = Matrix_Perspective(field_of_view, ratio, nearplane, farplane);
    glUniformMatrix4fv(g_view_uniform, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(g_projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

    DrawSky(game, screen);
    DrawEarth(game.scene.earth, now);
    for (const Laser& laser : game.scene.lasers)
    {
        DrawLaser(laser, game.player);
    }
    for (const Asteroid& asteroid : game.scene.asteroids)
    {
        DrawAsteroid(asteroid, now);
    }
    for (const Cow& cow : game.scene.cows)
    {
        DrawCow(cow);
    }
}

void DrawCrosshair(int width, int height)
{
    // Direto em coordenadas da tela (NDC), sem câmera nem projeção
    glUseProgram(g_program_id);
    glUniformMatrix4fv(g_view_uniform, 1, GL_FALSE, glm::value_ptr(Matrix_Identity()));
    glUniformMatrix4fv(g_projection_uniform, 1, GL_FALSE, glm::value_ptr(Matrix_Identity()));

    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    DrawObject(g_square, AIM, Matrix_Scale((float)CROSSHAIR_SIZE/width, (float)CROSSHAIR_SIZE/height, 1.0f));
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}
