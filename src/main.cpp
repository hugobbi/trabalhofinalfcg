// Henrique Uhlmann Gobbi e Lucas Campos
//     Universidade Federal do Rio Grande do Sul
//             Instituto de Informática
//       Departamento de Informática Aplicada
//
//    INF01047 Fundamentos de Computação Gráfica
//                   Trabalho Final
//

#define _USE_MATH_DEFINES // M_PI não existe no MinGW com -std=c++11 sem isto
#include <iostream>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

// Headers abaixo são específicos de C++
#include <string>
#include <vector>
#include <algorithm>

// Headers das bibliotecas OpenGL
#include <glad/glad.h>   // Criação de contexto OpenGL 3.3
#include <GLFW/glfw3.h>  // Criação de janelas do sistema operacional

// Headers da biblioteca GLM: criação de matrizes e vetores.
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/type_ptr.hpp>

// Headers locais, definidos na pasta "include/"
#include "matrices.h"
#include "collisions.h"
#include "scene.h"
#include "game.h"
#include "meshes.h"
#include "models.h"
#include "shaders.h"
#include "textrendering.h"
#include "textures.h"
#include "window.h"

#define MOUSE_SENSITIVITY 0.001f // radianos por unidade de tela
#define CAMERA_PHI_MAX (3.141592f/2)

// No começo da partida, a câmera aponta para onde surgem os asteroides
#define START_CAMERA_THETA 0.41f
#define START_CAMERA_PHI -0.26f

// =========================
// Declarações das funções
// =========================

// Declaração de várias funções utilizadas em main().  Essas estão definidas
// logo após a definição de main() neste arquivo.
void LoadShadersFromFiles(); // Carrega os shaders de vértice e fragmento, criando um programa de GPU

// Funções abaixo escrevem na janela informações do programa. Definidas após main().
void TextRendering_ShowFramesPerSecond(GLFWwindow* window);
void TextRendering_ShowGameVersion(GLFWwindow* window, std::string version);

void mostraContagem(GLFWwindow* window, int numAsteroids, int numCows, int ammo);

// Entrada e desenho do jogo. As regras estão em game.cpp.
PlayerInput ReadInput(const Controls& controls);
void HandleEvents(const Controls& controls, Game* game);
void StartMatch(Game* game);
void DrawObject(const Mesh& mesh, int object_id, const glm::mat4& model);
void DrawScene(const Game& game, float now);
void DrawHUD(GLFWwindow* window, const Game& game);

// =========================
// Variáveis globais
// =========================

// Modelos na placa de vídeo
Mesh g_sphere; // a Terra e os lasers
Mesh g_cube;   // o céu
Mesh g_asteroid;
Mesh g_cow;
Mesh g_square; // a mira

// Razão de proporção da janela (largura/altura)
float g_ScreenRatio = 1.0f;

// Variáveis da CÂMERA
float g_CameraTheta = 0.0f; // Ângulo no plano ZX em relação ao eixo Z
float g_CameraPhi = 0.0f;   // Ângulo em relação ao eixo Y
float g_CameraDistance = 2.5f;


bool g_pause = false;

// Fica false enquanto a tela inicial está aberta
bool g_started = false;

// Variável que controla se o texto informativo será mostrado na tela.
bool g_ShowInfoText = true;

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

// Variáveis que definem um programa de GPU (shaders). Veja função LoadShadersFromFiles().
GLuint program_id = 0;
GLint model_uniform;
GLint view_uniform;
GLint projection_uniform;
GLint object_id_uniform;
GLint bbox_min_uniform;
GLint bbox_max_uniform;

// =========================
// Programa principal
// =========================

static Mesh LoadMesh(const char* filename)
{
    ObjModel model = LoadObjModel(filename);
    ComputeNormals(&model);
    return UploadMesh(model);
}

int main(int argc, char* argv[])
{
    Controls controls = {};
    GLFWwindow* window = OpenWindow(&controls);

    // Carregamos os shaders de vértices e de fragmentos que serão utilizados
    // para renderização.
    LoadShadersFromFiles();

    // Carregamos as texturas
    for (GLuint i = 0; i < g_num_textures; ++i)
    {
        LoadTextureImage(g_textures[i].filename, i);
    }

    // Carregamos os modelos
    g_sphere   = UploadMesh(CreateSphere(96, 48));
    g_square   = UploadMesh(CreateSquare());
    g_cube     = LoadMesh("../../data/3d_models/cubemap.obj");
    g_asteroid = LoadMesh("../../data/3d_models/asteroid.obj");
    g_cow      = LoadMesh("../../data/3d_models/cow.obj");

    // Prepara a partida
    Game game;
    game.asteroidBounds = g_asteroid.bounds;
    game.cowBounds = g_cow.bounds;
    resetGame(&game);

    // Inicializamos o código para renderização de texto.
    TextRendering_Init();

    // Habilitamos o Z-buffer.
    glEnable(GL_DEPTH_TEST);

    // Habilitamos o antialiasing pedido na criação da janela.
    glEnable(GL_MULTISAMPLE);

    // Habilitamos o Backface Culling.
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    srand(time(0)); // sets random seed

    float last_frame = 0.0f;
    while (!glfwWindowShouldClose(window))
    {
        // O tempo entre quadros regula as animações em diferentes CPUs
        float current_frame = glfwGetTime();
        float delta_t = current_frame - last_frame;
        last_frame = current_frame;

        // Se a janela travar (ao ser arrastada, por exemplo), o jogo não dá um salto
        delta_t = std::min(delta_t, 0.1f);

        HandleEvents(controls, &game);
        if (g_started && !g_pause)
        {
            updateGame(&game, ReadInput(controls), delta_t);
        }
        ClearEvents(&controls);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        g_ScreenRatio = (float)width / height;

        DrawScene(game, current_frame);
        DrawHUD(window, game);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Finalizamos o uso dos recursos do sistema operacional
    glfwTerminate();

    // Fim do programa
    return 0;
}

// =========================
// Entrada e início da partida
// =========================

// Traduz teclas, mouse e câmera em um pedido para as regras do jogo
PlayerInput ReadInput(const Controls& controls)
{
    PlayerInput input;
    input.forward  = controls.forward;
    input.backward = controls.backward;
    input.left     = controls.left;
    input.right    = controls.right;
    input.up       = controls.up;
    input.down     = controls.down;
    input.shoot    = controls.shoot || controls.clicked;

    // Os ângulos da câmera viram uma direção
    input.view.x =  (float)cos(g_CameraPhi)*sin(g_CameraTheta);
    input.view.y = -(float)sin(g_CameraPhi);
    input.view.z =  (float)cos(g_CameraPhi)*cos(g_CameraTheta);
    input.view.w =  0.0f;

    return input;
}

// Começa uma partida nova, com a câmera voltada para onde surgem os asteroides
void StartMatch(Game* game)
{
    resetGame(game);
    g_CameraTheta = START_CAMERA_THETA;
    g_CameraPhi = START_CAMERA_PHI;
    g_started = true;
    g_pause = false;
}

// O mouse gira a câmera. O ângulo phi para antes de ela virar de cabeça para baixo.
static void RotateCamera(const Controls& controls)
{
    g_CameraTheta -= MOUSE_SENSITIVITY * controls.mouseX;
    g_CameraPhi   += MOUSE_SENSITIVITY * controls.mouseY;
    g_CameraPhi = std::max(-CAMERA_PHI_MAX, std::min(g_CameraPhi, CAMERA_PHI_MAX));
}

// Trata o que muda a tela, e não a partida
void HandleEvents(const Controls& controls, Game* game)
{
    if (controls.toggleInfo)
    {
        g_ShowInfoText = !g_ShowInfoText;
    }

    if (controls.reloadShaders)
    {
        LoadShadersFromFiles();
        printf("Shaders recarregados!\n");
    }

    if (controls.pause)
    {
        g_pause = !g_pause;
    }

    if (!g_pause)
    {
        RotateCamera(controls);
    }

    // ENTER começa na tela inicial e recomeça depois do fim de jogo
    if (controls.start && (!g_started || !game->player.state))
    {
        StartMatch(game);
    }
}

// =========================
// Desenho da cena
// =========================

// Desenha um modelo com a matriz de modelagem dada. O object_id diz aos shaders
// qual textura e qual iluminação usar.
void DrawObject(const Mesh& mesh, int object_id, const glm::mat4& model)
{
    const glm::vec3& min = mesh.bounds.min;
    const glm::vec3& max = mesh.bounds.max;
    glUniformMatrix4fv(model_uniform, 1, GL_FALSE, glm::value_ptr(model));
    glUniform1i(object_id_uniform, object_id);
    glUniform4f(bbox_min_uniform, min.x, min.y, min.z, 1.0f);
    glUniform4f(bbox_max_uniform, max.x, max.y, max.z, 1.0f);
    DrawMesh(mesh);
}

// Matriz que leva um modelo da origem até a posição dada
static glm::mat4 TranslateTo(const glm::vec4& position)
{
    return Matrix_Translate(position.x, position.y, position.z);
}

// Desenha o céu, a Terra e tudo que se move. Vale para o jogo rodando, pausado
// ou encerrado. Com o jogo pausado, os asteroides não andam, mas ainda giram.
void DrawScene(const Game& game, float now)
{
    const Scene& scene = game.scene;
    const Player& player = game.player;

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program_id);

    const bool free_camera = g_started && player.state;

    glm::vec4 world_up = glm::vec4(0.0f,1.0f,0.0f,0.0f); // Vetor "up" fixado para apontar para o "céu" (eixo Y global)
    glm::mat4 view;
    if (free_camera)
    {
        // Câmera livre
        view = Matrix_Camera_View(player.geometry.position, player.direction, world_up);
    }
    else
    {
        // Câmera look-at, em volta da Terra. Na tela inicial ela gira sozinha,
        // mais afastada. No fim de jogo, quem gira é o mouse.
        float theta = g_started ? g_CameraTheta : 0.05f * now;
        float phi   = g_started ? g_CameraPhi : 0.25f;
        float r     = g_started ? g_CameraDistance : 1.5f * g_CameraDistance;
        float y = r*sin(phi);
        float z = r*cos(phi)*cos(theta);
        float x = r*cos(phi)*sin(theta);

        glm::vec4 camera_position_c = glm::vec4(x,y,z,1.0f);
        glm::vec4 camera_lookat_l   = scene.earth.geometry.position;

        // Na tela inicial, mira à esquerda da Terra para abrir espaço ao texto
        if (!g_started)
        {
            glm::vec4 right = crossproduct(camera_lookat_l - camera_position_c, world_up);
            camera_lookat_l += -1.3f * right / norm(right);
        }

        view = Matrix_Camera_View(camera_position_c, camera_lookat_l - camera_position_c, world_up);
    }
    glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(view));

    float nearplane = -0.01f;
    float farplane  = -25.0f;
    float field_of_view = M_PI / 3.0f;
    glm::mat4 projection = Matrix_Perspective(field_of_view, g_ScreenRatio, nearplane, farplane);
    glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(projection));

    // Céu: um cubo em volta da câmera, desenhado antes de tudo e sem profundidade
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    if (free_camera)
    {
        DrawObject(g_cube, CUBEMAP, TranslateTo(player.geometry.position) * Matrix_Scale(10.0f, 10.0f, 10.0f));
    }
    else
    {
        DrawObject(g_cube, CUBEMAP, Matrix_Scale(5.0f, 5.0f, 5.0f));
    }
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);

    DrawObject(g_sphere, scene.earth.obj_id, TranslateTo(scene.earth.geometry.position)
                                           * Matrix_Rotate_Z(0.6f)
                                           * Matrix_Rotate_X(0.2f)
                                           * Matrix_Rotate_Y(now * 0.01f));

    for (const Laser& laser : scene.lasers)
    {
        // Só a uma certa distância, para o tiro não aparecer dentro da câmera
        if (calculateDistanceBetweenPoints(laser.geometry.position, player.geometry.position) < LASER_RENDER_THRESHOLD)
        {
            continue;
        }

        float radius = laser.geometry.radius;
        DrawObject(g_sphere, laser.obj_id, TranslateTo(laser.geometry.position) * Matrix_Scale(radius, radius, radius));
    }

    for (const Asteroid& asteroid : scene.asteroids)
    {
        DrawObject(g_asteroid, asteroid.obj_id, TranslateTo(asteroid.geometry.position)
                                              * Matrix_Rotate_X(asteroid.initialSpin + now * asteroid.spin.x)
                                              * Matrix_Rotate_Y(asteroid.initialSpin + now * asteroid.spin.y)
                                              * Matrix_Rotate_Z(asteroid.initialSpin + now * asteroid.spin.z));
    }

    for (const Cow& cow : scene.cows)
    {
        DrawObject(g_cow, cow.obj_id, TranslateTo(cow.geometry.position) * Matrix_Rotate_Y(M_PI));
    }
}

// =========================
// Texto e mira sobre a cena
// =========================

// Escreve um texto centralizado na horizontal, na altura y (de -1 a +1)
static void PrintCentered(GLFWwindow* window, const std::string& text, float y, float scale)
{
    float width = text.size() * TextRendering_CharWidth(window) * scale;
    TextRendering_PrintString(window, text, -width/2, y, scale);
}

// Tela inicial: objetivo e controles, com a Terra ao lado
static void DrawStartScreen(GLFWwindow* window)
{
    static const char* lines[] = {
        "Defenda a Terra dos asteroides e das vacas espaciais.",
        "Cada asteroide destruido rende municao. Nao acerte a Terra!",
        "",
        "Mouse            olhar",
        "Botao esquerdo   atirar",
        "W A S D          mover",
        "Shift / Ctrl     subir / descer",
        "P                pausar",
        "Esc              sair",
        "",
        "Pressione ENTER para comecar",
    };

    const float lineheight = TextRendering_LineHeight(window);
    const float x = -0.9f;
    float y = 0.5f;

    TextRendering_PrintString(window, "Samuel, o Destruidor de Asteroides", x, y, 1.6f);
    y -= 2.5f*lineheight;

    for (const char* line : lines)
    {
        TextRendering_PrintString(window, line, x, y, 1.0f);
        y -= 1.4f*lineheight;
    }
}

// Desenha por cima da cena a mira, os contadores e as mensagens
void DrawHUD(GLFWwindow* window, const Game& game)
{
    const Player& player = game.player;
    float lineheight = TextRendering_LineHeight(window);

    TextRendering_ShowFramesPerSecond(window);
    TextRendering_ShowGameVersion(window, "Versao Alpha");

    if (!g_started)
    {
        DrawStartScreen(window);
        return;
    }

    // Mira
    if (player.state)
    {
        glUseProgram(program_id); // o texto usa outro programa de GPU
        glDisable(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST);

        glUniformMatrix4fv(projection_uniform, 1, GL_FALSE, glm::value_ptr(Matrix_Identity()));
        glUniformMatrix4fv(view_uniform, 1, GL_FALSE, glm::value_ptr(Matrix_Identity()));

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        DrawObject(g_square, AIM, Matrix_Scale(5.0f/width, 5.0f/height, 1.0f));

        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);
    }

    // Fim de jogo
    if (!player.state)
    {
        std::string mensagemMorte;
        switch (player.gameOver)
        {
            case GameOver::EarthShot:
                mensagemMorte = "Voce destruiu a Terra :/";
                break;
            case GameOver::EarthDestroyed:
                mensagemMorte = "A Terra foi destruida :(";
                break;
            case GameOver::PlayerHit:
                mensagemMorte = "E morreu :(";
                break;
            case GameOver::None:
                break;
        }

        PrintCentered(window, mensagemMorte, 0.0f, 2.0f);
        PrintCentered(window, "Obrigado por jogar! ENTER para jogar de novo, ESC para sair", -1.5f*lineheight, 1.0f);
    }

    if (g_pause)
    {
        TextRendering_PrintString(window, "Pausado", -1.0f, 1.0f-lineheight, 1.0f);
    }

    mostraContagem(window, player.asteroids_destroyed, player.cows_destroyed, player.ammo);
}

void mostraContagem(GLFWwindow* window, int numAsteroids, int numCows, int ammo)
{
    float lineheight = TextRendering_LineHeight(window);

    std::string mensagemAsteroide = "Asteroides destruidos: " + std::to_string(numAsteroids);
    TextRendering_PrintString(window, mensagemAsteroide, -1.0f+lineheight, -1.0f+lineheight, 1.3f);

    std::string mensagemAmmo = "Municao : " + std::to_string(ammo);
    TextRendering_PrintString(window, mensagemAmmo, -1.0f+lineheight, -1.0f+3.2f*lineheight, 1.3f);

    std::string mensagemVaca= "Vacas destruidas: " + std::to_string(numCows);
    TextRendering_PrintString(window, mensagemVaca, -1.0f+lineheight, -1.0f+2.2f*lineheight, 1.3f);
}

// =========================
// Shaders
// =========================

// Função que carrega os shaders de vértices e de fragmentos que serão
// utilizados para renderização.
//
void LoadShadersFromFiles()
{
    // glDeleteProgram() ignora o zero da primeira vez
    glDeleteProgram(program_id);
    program_id = LoadGpuProgram("../../src/shader_vertex.glsl", "../../src/shader_fragment.glsl");

    // Buscamos o endereço das variáveis definidas dentro do Vertex Shader.
    // Utilizaremos estas variáveis para enviar dados para a placa de vídeo
    // (GPU)! Veja arquivo "shader_vertex.glsl" e "shader_fragment.glsl".
    model_uniform           = glGetUniformLocation(program_id, "model"); // Variável da matriz "model"
    view_uniform            = glGetUniformLocation(program_id, "view"); // Variável da matriz "view" em shader_vertex.glsl
    projection_uniform      = glGetUniformLocation(program_id, "projection"); // Variável da matriz "projection" em shader_vertex.glsl
    object_id_uniform       = glGetUniformLocation(program_id, "object_id"); // Variável "object_id" em shader_fragment.glsl
    bbox_min_uniform        = glGetUniformLocation(program_id, "bbox_min");
    bbox_max_uniform        = glGetUniformLocation(program_id, "bbox_max");

    // Cada variável de textura dos shaders aponta para a sua unidade
    glUseProgram(program_id);
    for (GLuint i = 0; i < g_num_textures; ++i)
    {
        glUniform1i(glGetUniformLocation(program_id, g_textures[i].uniform), i);
    }
    glUseProgram(0);
}

// =========================
// Informações nos cantos da tela
// =========================

// Escrevemos na tela o número de quadros renderizados por segundo (frames per
// second).
void TextRendering_ShowFramesPerSecond(GLFWwindow* window)
{
    if (!g_ShowInfoText)
    {
        return;
    }

    // Variáveis estáticas (static) mantém seus valores entre chamadas
    // subsequentes da função!
    static float old_seconds = (float)glfwGetTime();
    static int   ellapsed_frames = 0;
    static char  buffer[20] = "?? fps";
    static int   numchars = 7;

    ellapsed_frames += 1;

    // Recuperamos o número de segundos que passou desde a execução do programa
    float seconds = (float)glfwGetTime();

    // Número de segundos desde o último cálculo do fps
    float ellapsed_seconds = seconds - old_seconds;

    if (ellapsed_seconds > 1.0f)
    {
        numchars = snprintf(buffer, 20, "%.2f fps", ellapsed_frames / ellapsed_seconds);

        old_seconds = seconds;
        ellapsed_frames = 0;
    }

    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);

    TextRendering_PrintString(window, buffer, 1.0f-(numchars + 1)*charwidth, 1.0f-lineheight, 1.0f);
}

void TextRendering_ShowGameVersion(GLFWwindow* window, std::string version)
{
    float lineheight = TextRendering_LineHeight(window);
    float charwidth = TextRendering_CharWidth(window);
    static int numchars = version.size();

    TextRendering_PrintString(window, version, 1.0f-(numchars + 1)*charwidth, -1.0f+lineheight, 1.0f);
}
