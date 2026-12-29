#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "alerts.h"
#include "crosshair.h"
#include "hud.h"
#include "shapes.h"
#include "textrendering.h"

#define GAME_TITLE "Samuel, o Destruidor de Asteroides"
#define IMPACT_WARNING_DURATION 2.5f // segundos

// Quem informa a versão é o Makefile, que a lê do CHANGELOG
#ifndef GAME_VERSION
#define GAME_VERSION "?"
#endif

// =========================
// Posicionamento
// =========================

static void PrintLeft(GLFWwindow* window, const std::string& text, float y, float scale)
{
    TextRendering_PrintString(window, text, -1.0f + TextRendering_LineHeight(window), y, scale);
}

static void PrintCentered(GLFWwindow* window, const std::string& text, float y, float scale)
{
    TextRendering_PrintString(window, text, -0.5f*TextRendering_Width(window, text, scale), y, scale);
}

static void PrintRight(GLFWwindow* window, const std::string& text, float y)
{
    const float width = TextRendering_Width(window, text) + TextRendering_CharWidth(window);
    TextRendering_PrintString(window, text, 1.0f - width, y);
}

// Retângulo escuro no centro da tela, para o texto por cima dele aparecer bem.
// As medidas são frações da tela.
static void DrawPanel(GLFWwindow* window, float width, float height)
{
    int window_width, window_height;
    glfwGetWindowSize(window, &window_width, &window_height);
    BeginShapes(window_width, window_height);
    DrawRectangle(0.0f, 0.0f, width*window_width, height*window_height, Color(0.0f, 0.0f, 0.0f, 0.65f));
    EndShapes();
}

// =========================
// Cantos da tela
// =========================

// Quadros desenhados por segundo, medidos a cada segundo
static void DrawFramesPerSecond(GLFWwindow* window)
{
    static float last_time = glfwGetTime();
    static int frames = 0;
    static std::string text = "?? fps";

    frames++;
    float now = glfwGetTime();
    if (now - last_time > 1.0f)
    {
        char buffer[20];
        snprintf(buffer, sizeof(buffer), "%.2f fps", frames / (now - last_time));
        text = buffer;
        last_time = now;
        frames = 0;
    }

    PrintRight(window, text, 1.0f - TextRendering_LineHeight(window));
}

// Um quadrado por vida da Terra, na coluna dos números. As vidas perdidas ficam
// escuras.
static void DrawLives(GLFWwindow* window, int lives, float y)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    const float size = 11.0f;
    const float left = TextRendering_LineHeight(window) + 1.3f*TextRendering_Width(window, "Pontos   ") - 1.0f;

    BeginShapes(width, height);
    for (int i = 0; i < EARTH_LIVES; ++i)
    {
        const Color color = i < lives ? Color(0.35f, 0.70f, 1.0f, 1.0f) : Color(0.25f, 0.25f, 0.25f, 0.90f);
        const float x = 0.5f*width*left + (i + 0.5f)*1.5f*size;
        DrawRectangle(x, 0.5f*height*y + 0.45f*size, size + 2.0f, size + 2.0f, Color(0.0f, 0.0f, 0.0f, 0.6f));
        DrawRectangle(x, 0.5f*height*y + 0.45f*size, size, size, color);
    }
    EndShapes();
}

static void DrawCounters(GLFWwindow* window, const Game& game)
{
    const Player& player = game.player;
    const float lineheight = TextRendering_LineHeight(window);
    PrintLeft(window, "Terra", -1.0f + 4.2f*lineheight, 1.3f);
    DrawLives(window, game.scene.earth.lives, -1.0f + 4.2f*lineheight);
    PrintLeft(window, "Pontos   " + std::to_string(player.score), -1.0f + 2.6f*lineheight, 1.3f);
    PrintLeft(window, "Munição  " + std::to_string(player.ammo), -1.0f + lineheight, 1.3f);
}

// Fase atual e segundos que faltam para a próxima
static void DrawPhase(GLFWwindow* window, const Game& game)
{
    const float lineheight = TextRendering_LineHeight(window);
    const float y = 1.0f - 1.5f*lineheight;
    if (phasesFinished(game))
    {
        PrintCentered(window, "Destrua os que restam!", y, 1.3f);
        return;
    }

    const int phase = currentPhase(game);
    const float elapsed = game.time - (phase - 1)*PHASE_DURATION;
    const int remaining = std::ceil(PHASE_DURATION - elapsed);
    PrintCentered(window, "Fase " + std::to_string(phase) + " de " + std::to_string(NUM_PHASES)
                        + " - " + std::to_string(remaining) + " s", y, 1.3f);

    // Anuncia cada fase por dois segundos, no meio da tela
    if (elapsed < 2.0f)
    {
        PrintCentered(window, "Fase " + std::to_string(phase), 0.35f, 3.0f);
    }
}

// Aviso de que a Terra perdeu uma vida: um clarão vermelho e o que resta
static void DrawImpactWarning(GLFWwindow* window, const Game& game)
{
    const float elapsed = game.time - game.lastImpactTime;
    if (elapsed >= IMPACT_WARNING_DURATION)
    {
        return;
    }

    int width, height;
    glfwGetWindowSize(window, &width, &height);
    const float flash = 0.35f * std::max(0.0f, 1.0f - elapsed/0.6f);
    BeginShapes(width, height);
    DrawRectangle(0.0f, 0.0f, width, height, Color(1.0f, 0.1f, 0.05f, flash));
    EndShapes();

    const int lives = game.scene.earth.lives;
    PrintCentered(window, "A Terra foi atingida!", 0.60f, 2.0f);
    PrintCentered(window, lives == 1 ? "O próximo impacto a destrói" : "Ela aguenta mais " + std::to_string(lives - 1) + " impacto" + (lives > 2 ? "s" : ""), 0.52f, 1.3f);
}

// =========================
// Mensagens
// =========================

// Escreve uma lista de linhas para baixo e devolve a altura da próxima
static float PrintLines(GLFWwindow* window, const std::vector<std::string>& lines, float x, float y)
{
    for (const std::string& line : lines)
    {
        TextRendering_PrintString(window, line, x, y);
        y -= 1.4f*TextRendering_LineHeight(window);
    }
    return y;
}

// Controles e ajustes, que aparecem na tela inicial e na pausa
static float DrawControls(GLFWwindow* window, const Settings& settings, float x, float y)
{
    const std::string sensitivity = std::to_string(settings.sensitivity);
    return PrintLines(window, {
        "Mouse            olhar",
        "Botão esquerdo   atirar",
        "W A S D          mover",
        "Shift / Ctrl     subir / descer",
        "P ou Esc         pausar",
        "F                tela cheia",
        std::string("M                som: ") + (settings.muted ? "desligado" : "ligado"),
        "Setas < e >      sensibilidade do mouse: " + sensitivity,
    }, x, y);
}

// Tela inicial: objetivo e controles, com a Terra ao lado
static void DrawStartScreen(GLFWwindow* window, const Screen& screen)
{
    const float lineheight = TextRendering_LineHeight(window);
    const float x = -0.9f;
    float y = 0.5f;
    TextRendering_PrintString(window, GAME_TITLE, x, y, 1.6f);

    y = PrintLines(window, {
        "Defenda a Terra por 5 fases. O terceiro impacto a destrói,",
        "e um tiro seu nela também conta!",
        "",
        "Asteroide: 10 pontos e 2 tiros",
        "Vaca:      50 pontos e 5 tiros",
        "Os pontos são multiplicados pelo número da fase.",
        "",
    }, x, y - 2.5f*lineheight);
    y = DrawControls(window, screen.settings, x, y);
    y = PrintLines(window, { "", "Pressione Enter para começar ou Esc para sair", "" }, x, y);

    if (screen.record > 0)
    {
        TextRendering_PrintString(window, "Recorde: " + std::to_string(screen.record), x, y, 1.3f);
    }
}

// Pausa: a partida fica ao fundo, escurecida
static void DrawPauseScreen(GLFWwindow* window, const Screen& screen)
{
    DrawPanel(window, 1.0f, 1.0f);

    const float lineheight = TextRendering_LineHeight(window);
    PrintCentered(window, "Pausado", 0.4f, 2.5f);

    // Bloco alinhado à esquerda, com umas 42 letras de largura
    const float x = -21*TextRendering_CharWidth(window);
    const float y = DrawControls(window, screen.settings, x, 0.4f - 4.0f*lineheight);
    PrintCentered(window, "P ou Enter para continuar, Esc para sair", y - 1.5f*lineheight, 1.2f);
}

static const char* GameOverMessage(GameOver reason)
{
    switch (reason)
    {
        case GameOver::Victory:        return "Você salvou a Terra! :D";
        case GameOver::EarthShot:      return "Você destruiu a Terra :/";
        case GameOver::EarthDestroyed: return "A Terra foi destruída :(";
        case GameOver::PlayerHit:      return "E morreu :(";
        case GameOver::None:           break;
    }
    return "";
}

static void DrawGameOver(GLFWwindow* window, const Player& player, const Screen& screen)
{
    const float lineheight = TextRendering_LineHeight(window);
    DrawPanel(window, 0.5f*56*TextRendering_CharWidth(window), 0.5f*16*lineheight);
    PrintCentered(window, GameOverMessage(player.gameOver), 4.0f*lineheight, 2.0f);

    PrintCentered(window, "Pontos: " + std::to_string(player.score), 1.0f*lineheight, 1.6f);
    PrintCentered(window, screen.newRecord ? "Novo recorde!" : "Recorde: " + std::to_string(screen.record), -1.0f*lineheight, 1.3f);
    PrintCentered(window, "Asteroides destruídos: " + std::to_string(player.asteroids_destroyed)
                        + "   Vacas: " + std::to_string(player.cows_destroyed), -3.0f*lineheight, 1.0f);

    PrintCentered(window, "Enter para jogar de novo, Esc para sair", -6.0f*lineheight, 1.0f);
}

// =========================
// Tudo junto
// =========================

void DrawHUD(GLFWwindow* window, const Game& game, const Screen& screen, const glm::mat4& scene_to_screen)
{
    const Player& player = game.player;
    const float lineheight = TextRendering_LineHeight(window);

    if (screen.showInfo)
    {
        DrawFramesPerSecond(window);
    }
    PrintRight(window, "Versão " GAME_VERSION, -1.0f + lineheight);

    if (!screen.started)
    {
        DrawStartScreen(window, screen);
        return;
    }

    if (screen.paused)
    {
        DrawPauseScreen(window, screen);
        DrawCounters(window, game);
    }
    else if (player.state)
    {
        DrawAlerts(window, game, scene_to_screen);

        int width, height;
        glfwGetWindowSize(window, &width, &height);
        BeginShapes(width, height);
        DrawCrosshair(game);
        EndShapes();
        if (player.ammo == 0)
        {
            PrintCentered(window, "Sem munição! Recarregando...", -3.2f*lineheight, 1.0f);
        }

        DrawImpactWarning(window, game);
        DrawPhase(window, game);
        DrawCounters(window, game);
    }
    else
    {
        DrawGameOver(window, player, screen);
    }
}
