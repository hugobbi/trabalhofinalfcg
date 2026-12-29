// Henrique Uhlmann Gobbi e Lucas Campos
//     Universidade Federal do Rio Grande do Sul
//             Instituto de Informática
//       Departamento de Informática Aplicada
//
//    INF01047 Fundamentos de Computação Gráfica
//                   Trabalho Final
//

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "game.h"
#include "hud.h"
#include "record.h"
#include "render.h"
#include "shapes.h"
#include "sound.h"
#include "textrendering.h"
#include "window.h"

#define MOUSE_SPEED 0.0001f // radianos por unidade de tela, em sensibilidade 1
#define CAMERA_PHI_MAX (3.141592f/2)
#define RECORD_FILE "bin/recorde.txt"
#define SETTINGS_FILE "bin/ajustes.txt"

// No começo da partida, a câmera aponta para onde surgem os asteroides
#define START_CAMERA_THETA 0.41f
#define START_CAMERA_PHI -0.26f

// =========================
// Partida e câmera
// =========================

static void StartMatch(Game* game, Screen* screen)
{
    resetGame(game);
    screen->cameraTheta = START_CAMERA_THETA;
    screen->cameraPhi = START_CAMERA_PHI;
    screen->started = true;
    screen->paused = false;
}

// Muda o ângulo phi da câmera, que para antes de virar de cabeça para baixo
static void SetCameraPhi(float phi, Screen* screen)
{
    screen->cameraPhi = std::max(-CAMERA_PHI_MAX, std::min(phi, CAMERA_PHI_MAX));
}

// Leva a câmera look-at para o lado da Terra onde aconteceu a última explosão
static void LookAtImpact(const Game& game, Screen* screen)
{
    const glm::vec4 impact = game.scene.explosions.back().position - game.scene.earth.geometry.position;
    screen->cameraTheta = std::atan2(impact.x, impact.z) + 0.35f;
    SetCameraPhi(std::atan2(impact.y, std::hypot(impact.x, impact.z)) - 0.45f, screen);
}

// Fim da partida: guarda a pontuação, se ela bater o recorde, e mostra o estrago
static void FinishMatch(const Game& game, Screen* screen)
{
    screen->newRecord = game.player.score > screen->record;
    if (screen->newRecord)
    {
        screen->record = game.player.score;
        SaveRecord(RECORD_FILE, screen->record);
    }

    if (game.player.gameOver == GameOver::EarthDestroyed || game.player.gameOver == GameOver::EarthShot)
    {
        LookAtImpact(game, screen);
    }
}

// O mouse gira a câmera
static void RotateCamera(const Controls& controls, Screen* screen)
{
    const float speed = MOUSE_SPEED * screen->settings.sensitivity;
    screen->cameraTheta -= speed * controls.mouseX;
    SetCameraPhi(screen->cameraPhi + speed * controls.mouseY, screen);
}

// Muda as preferências e as guarda, para valerem na próxima vez
static void ChangeSettings(const Controls& controls, Settings* settings)
{
    if (controls.sensitivity != 0)
    {
        const int sensitivity = settings->sensitivity + controls.sensitivity;
        settings->sensitivity = std::max(MIN_SENSITIVITY, std::min(sensitivity, MAX_SENSITIVITY));
        SaveSettings(SETTINGS_FILE, *settings);
    }

    if (controls.toggleSound)
    {
        settings->muted = !settings->muted;
        SetMuted(settings->muted);
        SaveSettings(SETTINGS_FILE, *settings);
    }
}

// Durante a partida, Esc abre a pausa. Nas outras telas, fecha o jogo.
static void HandlePause(GLFWwindow* window, const Controls& controls, const Game& game, Screen* screen)
{
    const bool playing = screen->started && game.player.state;
    if (controls.escape && (!playing || screen->paused))
    {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }
    else if (playing && screen->paused)
    {
        screen->paused = !(controls.pause || controls.start);
    }
    else if (playing)
    {
        screen->paused = controls.pause || controls.escape || controls.lostFocus;
    }
}

// Trata o que muda a tela, e não a partida
static void HandleEvents(GLFWwindow* window, const Controls& controls, Game* game, Screen* screen)
{
    if (controls.toggleInfo)
    {
        screen->showInfo = !screen->showInfo;
    }

    ChangeSettings(controls, &screen->settings);

    if (controls.toggleFullScreen)
    {
        ToggleFullScreen(window);
    }

    if (controls.reloadShaders)
    {
        LoadShaders();
    }

    HandlePause(window, controls, *game, screen);

    if (screen->started && !screen->paused)
    {
        RotateCamera(controls, screen);
    }

    // ENTER começa na tela inicial e recomeça depois do fim de jogo
    if (controls.start && (!screen->started || !game->player.state))
    {
        StartMatch(game, screen);
    }

    // O mouse gira a câmera na partida e na tela final. Fora disso, fica livre.
    CaptureMouse(window, screen->started && !screen->paused);
}

// Traduz teclas, mouse e câmera em um pedido para as regras do jogo
static PlayerInput ReadInput(const Controls& controls, const Screen& screen)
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
    input.view.x =  (float)cos(screen.cameraPhi)*sin(screen.cameraTheta);
    input.view.y = -(float)sin(screen.cameraPhi);
    input.view.z =  (float)cos(screen.cameraPhi)*cos(screen.cameraTheta);
    input.view.w =  0.0f;

    return input;
}

// =========================
// Laço principal
// =========================

// Avança e desenha um quadro
static void RunFrame(GLFWwindow* window, Controls* controls, Game* game, Screen* screen)
{
    // O tempo entre quadros regula as animações em diferentes CPUs. Se a janela
    // travar (ao ser arrastada, por exemplo), o jogo não dá um salto.
    static float last_time = 0.0f;
    const float now = glfwGetTime();
    const float delta_t = std::min(now - last_time, 0.1f);
    last_time = now;

    HandleEvents(window, *controls, game, screen);
    if (screen->started && !screen->paused)
    {
        updateGame(game, ReadInput(*controls, *screen), delta_t);
        PlayGameSounds(*game);
        if (game->events.ended)
        {
            FinishMatch(*game, screen);
        }
    }
    ClearEvents(controls);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (width == 0 || height == 0)
    {
        return; // janela minimizada
    }
    const float ratio = (float)width/height;
    DrawScene(*game, *screen, ratio, now);
    DrawHUD(window, *game, *screen, SceneToScreen(*game, *screen, ratio, now));
}

int main()
{
    Controls controls = {};
    GLFWwindow* window = OpenWindow(&controls);
    LoadGraphics();
    InitShapes();
    TextRendering_Init();
    OpenSound();

    Game game;
    game.asteroidBounds = AsteroidBounds();
    game.cowBounds = CowBounds();
    resetGame(&game);
    srand(time(0));

    Screen screen = {};
    screen.showInfo = true;
    screen.record = LoadRecord(RECORD_FILE);
    screen.settings = LoadSettings(SETTINGS_FILE);
    SetMuted(screen.settings.muted);

    while (!glfwWindowShouldClose(window))
    {
        RunFrame(window, &controls, &game, &screen);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    CloseSound();
    glfwTerminate();
    return 0;
}
