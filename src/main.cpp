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

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

// =========================
// Declarações das funções
// =========================

// Declaração de várias funções utilizadas em main().  Essas estão definidas
// logo após a definição de main() neste arquivo.
void LoadShadersFromFiles(); // Carrega os shaders de vértice e fragmento, criando um programa de GPU

// Funções abaixo escrevem na janela informações do programa. Definidas após main().
void TextRendering_ShowFramesPerSecond(GLFWwindow* window);
void TextRendering_ShowGameVersion(GLFWwindow* window, std::string version);

// Funções callback para comunicação com o sistema operacional e interação do
// usuário. Veja mais comentários nas definições das mesmas, abaixo.
void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
void ErrorCallback(int error, const char* description);
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mode);
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);

void mostraContagem(GLFWwindow* window, int numAsteroids, int numCows, int ammo);

// Entrada e desenho do jogo. As regras estão em game.cpp.
PlayerInput ReadInput();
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

// Razão de proporção da janela (largura/altura). Veja função FramebufferSizeCallback().
float g_ScreenRatio = 1.0f;

// "g_LeftMouseButtonPressed = true" se o usuário está com o botão esquerdo do mouse
// pressionado no momento atual. Veja função MouseButtonCallback().
bool g_LeftMouseButtonPressed = false;

// Um toque rápido no trackpad pode apertar e soltar o botão entre dois quadros.
// O clique fica guardado aqui até ReadInput() entregá-lo ao jogo.
bool g_ShotRequested = false;

// Variáveis da CÂMERA
float g_CameraTheta = 0.0f; // Ângulo no plano ZX em relação ao eixo Z
float g_CameraPhi = 0.0f;   // Ângulo em relação ao eixo Y
float g_CameraDistance = 2.5f;


bool w_press = false;
bool a_press = false;
bool s_press = false;
bool d_press = false;
bool shift_press = false;
bool ctrl_press = false;

bool g_pause = false;

// Fica false enquanto a tela inicial está aberta
bool g_started = false;

// "g_EnterPressed = true" se o usuário apertou ENTER desde o último quadro
bool g_EnterPressed = false;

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
    // Inicializamos a biblioteca GLFW, utilizada para criar uma janela do
    // sistema operacional, onde poderemos renderizar com OpenGL.
    int success = glfwInit();
    if (!success)
    {
        fprintf(stderr, "ERROR: glfwInit() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos o callback para impressão de erros da GLFW no terminal
    glfwSetErrorCallback(ErrorCallback);

    // Pedimos para utilizar OpenGL versão 3.3 (ou superior)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    #ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif

    // Pedimos para utilizar o perfil "core", isto é, utilizaremos somente as
    // funções modernas de OpenGL.
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Quatro amostras por pixel, para suavizar o contorno dos modelos (antialiasing)
    glfwWindowHint(GLFW_SAMPLES, 4);

    // Criamos uma janela do sistema operacional
    GLFWwindow* window;
    window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "INF01047 - Samuel, o Destruidor de Asteroides", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        fprintf(stderr, "ERROR: glfwCreateWindow() failed.\n");
        std::exit(EXIT_FAILURE);
    }

    // Definimos a função de callback que será chamada sempre que o usuário
    // pressionar alguma tecla do teclado ...
    glfwSetKeyCallback(window, KeyCallback);
    // ... ou clicar os botões do mouse ...
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    // ... ou movimentar o cursor do mouse em cima da janela ...
    glfwSetCursorPosCallback(window, CursorPosCallback);

    // Indicamos que as chamadas OpenGL deverão renderizar nesta janela
    glfwMakeContextCurrent(window);

    // Um quadro por atualização da tela, para não renderizar quadros à toa
    glfwSwapInterval(1);

    // Carregamento de todas funções definidas por OpenGL 3.3, utilizando a
    // biblioteca GLAD.
    gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);

    // Definimos a função de callback que será chamada sempre que a janela for
    // redimensionada, por consequência alterando o tamanho do "framebuffer"
    // (região de memória onde são armazenados os pixels da imagem).
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    // Em telas Retina o framebuffer é maior que a janela, então perguntamos o seu tamanho.
    int largura_fb, altura_fb;
    glfwGetFramebufferSize(window, &largura_fb, &altura_fb);
    FramebufferSizeCallback(window, largura_fb, altura_fb); // Forçamos a chamada do callback acima, para definir g_ScreenRatio.

    // Imprimimos no terminal informações sobre a GPU do sistema
    const GLubyte *vendor      = glGetString(GL_VENDOR);
    const GLubyte *renderer    = glGetString(GL_RENDERER);
    const GLubyte *glversion   = glGetString(GL_VERSION);
    const GLubyte *glslversion = glGetString(GL_SHADING_LANGUAGE_VERSION);

    printf("GPU: %s, %s, OpenGL %s, GLSL %s\n", vendor, renderer, glversion, glslversion);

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

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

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

        // ENTER começa na tela inicial e recomeça depois do fim de jogo
        if (g_EnterPressed && (!g_started || !game.player.state))
        {
            StartMatch(&game);
        }
        g_EnterPressed = false;

        // Lê a entrada mesmo na tela inicial e na pausa, para um clique dado ali
        // não virar um tiro depois
        const PlayerInput input = ReadInput();
        if (g_started && !g_pause)
        {
            updateGame(&game, input, delta_t);
        }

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

// Junta o estado das teclas e do mouse em um pedido para as regras do jogo
PlayerInput ReadInput()
{
    PlayerInput input;
    input.forward  = w_press;
    input.backward = s_press;
    input.left     = a_press;
    input.right    = d_press;
    input.up       = shift_press;
    input.down     = ctrl_press;
    input.shoot    = g_LeftMouseButtonPressed || g_ShotRequested;
    g_ShotRequested = false;

    // Câmera livre: os ângulos do mouse viram uma direção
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
    g_CameraTheta = 0.41f;
    g_CameraPhi = -0.26f;
    g_started = true;
    g_pause = false;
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
// Funções chamadas pela GLFW
// =========================

// Definição da função que será chamada sempre que a janela do sistema
// operacional for redimensionada, por consequência alterando o tamanho do
// "framebuffer" (região de memória onde são armazenados os pixels da imagem).
void FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    // Indicamos que queremos renderizar em toda região do framebuffer. A
    // função "glViewport" define o mapeamento das "normalized device
    // coordinates" (NDC) para "pixel coordinates".  Essa é a operação de
    // "Screen Mapping" ou "Viewport Mapping" vista em aula ({+ViewportMapping2+}).
    glViewport(0, 0, width, height);

    // Atualizamos também a razão que define a proporção da janela (largura /
    // altura), a qual será utilizada na definição das matrizes de projeção,
    // tal que não ocorra distorções durante o processo de "Screen Mapping"
    // acima, quando NDC é mapeado para coordenadas de pixels. Veja slides 205-215 do documento Aula_09_Projecoes.pdf.
    //
    // O cast para float é necessário pois números inteiros são arredondados ao
    // serem divididos!
    g_ScreenRatio = (float)width / height;
}

// Função callback chamada sempre que o usuário aperta algum dos botões do mouse
void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        g_LeftMouseButtonPressed = true;
        g_ShotRequested = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        g_LeftMouseButtonPressed = false;
    }
}

// Função callback chamada sempre que o usuário movimentar o cursor do mouse em
// cima da janela OpenGL.
void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    // Deslocamento do mouse desde o evento anterior
    static bool primeiro_evento = true;
    static double x_anterior = 0.0, y_anterior = 0.0;
    if (primeiro_evento) { x_anterior = xpos; y_anterior = ypos; primeiro_evento = false; }
    float dx = xpos - x_anterior;
    float dy = ypos - y_anterior;
    x_anterior = xpos;
    y_anterior = ypos;

    // Atualizamos parâmetros da câmera com os deslocamentos
    const float sensibilidade = 0.001f; // radianos por unidade de tela
    if (!g_pause)
    {
        g_CameraTheta -= sensibilidade * dx;
        g_CameraPhi   += sensibilidade * dy;
    }

    // Em coordenadas esféricas, o ângulo phi deve ficar entre -pi/2 e +pi/2.
    float phimax = 3.141592f/2;
    float phimin = -phimax;

    if (g_CameraPhi > phimax)
    {
        g_CameraPhi = phimax;
    }

    if (g_CameraPhi < phimin)
    {
        g_CameraPhi = phimin;
    }
}

// Definição da função que será chamada sempre que o usuário pressionar alguma
// tecla do teclado. Veja http://www.glfw.org/docs/latest/input_guide.html#input_key
void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mod)
{
    // Se o usuário pressionar a tecla ESC, fechamos a janela.
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    // ENTER começa ou recomeça a partida. Quem decide é o laço principal, em main().
    if ((key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) && action == GLFW_PRESS)
    {
        g_EnterPressed = true;
    }

    if (key == GLFW_KEY_W)
    {
        if (action == GLFW_PRESS)
        {
            w_press = true;
        }
        else if (action == GLFW_RELEASE)
        {
            w_press = false;
        }
    }

    if (key == GLFW_KEY_A)
    {
        if (action == GLFW_PRESS)
        {
            a_press = true;
        }
        else if (action == GLFW_RELEASE)
        {
            a_press = false;
        }
    }

    if (key == GLFW_KEY_S)
    {
        if (action == GLFW_PRESS)
        {
            s_press = true;
        }
        else if (action == GLFW_RELEASE)
        {
            s_press = false;
        }
    }

    if (key == GLFW_KEY_D)
    {
        if (action == GLFW_PRESS)
        {
            d_press = true;
        }
        else if (action == GLFW_RELEASE)
        {
            d_press = false;
        }
    }

    if (key == GLFW_KEY_LEFT_SHIFT)
    {
        if (action == GLFW_PRESS)
        {
            shift_press = true;
        }
        else if (action == GLFW_RELEASE)
        {
            shift_press = false;
        }
    }

    if (key == GLFW_KEY_LEFT_CONTROL)
    {
        if (action == GLFW_PRESS)
        {
            ctrl_press = true;
        }
        else if (action == GLFW_RELEASE)
        {
            ctrl_press = false;
        }
    }

    // Se o usuário apertar a tecla H, fazemos um "toggle" do texto informativo mostrado na tela.
    if (key == GLFW_KEY_H && action == GLFW_PRESS)
    {
        g_ShowInfoText = !g_ShowInfoText;
    }

    // Se o usuário apertar a tecla R, recarregamos os shaders dos arquivos "shader_fragment.glsl" e "shader_vertex.glsl".
    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        LoadShadersFromFiles();
        fprintf(stdout,"Shaders recarregados!\n");
        fflush(stdout);
    }

    // Se o usuário apertar o jogo troca entre pausado e não
    if (key == GLFW_KEY_P && action == GLFW_PRESS)
    {
        g_pause = !g_pause;
    }
}

// Definimos o callback para impressão de erros da GLFW no terminal
void ErrorCallback(int error, const char* description)
{
    fprintf(stderr, "ERROR: GLFW: %s\n", description);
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
