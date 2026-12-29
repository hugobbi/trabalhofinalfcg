#include <cmath>
#include <cstdio>
#include <string>

#include "alerts.h"
#include "crosshair.h"
#include "hud.h"
#include "shapes.h"
#include "textrendering.h"

#define GAME_TITLE "Samuel, o Destruidor de Asteroides"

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
    float width = text.size() * TextRendering_CharWidth(window) * scale;
    TextRendering_PrintString(window, text, -width/2, y, scale);
}

static void PrintRight(GLFWwindow* window, const std::string& text, float y)
{
    float width = (text.size() + 1) * TextRendering_CharWidth(window);
    TextRendering_PrintString(window, text, 1.0f - width, y);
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

static void DrawCounters(GLFWwindow* window, const Player& player)
{
    const float lineheight = TextRendering_LineHeight(window);
    PrintLeft(window, "Pontos  : " + std::to_string(player.score), -1.0f + 2.6f*lineheight, 1.3f);
    PrintLeft(window, "Municao : " + std::to_string(player.ammo), -1.0f + lineheight, 1.3f);
    if (player.state && player.ammo == 0)
    {
        PrintCentered(window, "Sem municao! Recarregando...", -3.2f*lineheight, 1.0f);
    }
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

// =========================
// Mensagens
// =========================

static std::string DescribeSettings(const Settings& settings)
{
    return "Sensibilidade do mouse: " + std::to_string(settings.sensitivity)
         + "      Som: " + (settings.muted ? "desligado" : "ligado");
}

// Tela inicial: objetivo e controles, com a Terra ao lado
static void DrawStartScreen(GLFWwindow* window, const Screen& screen)
{
    static const char* lines[] = {
        "Defenda a Terra por 5 fases. E nao acerte a propria Terra!",
        "",
        "Asteroide: 10 pontos e 2 tiros",
        "Vaca:      50 pontos e 5 tiros",
        "Os pontos sao multiplicados pelo numero da fase.",
        "",
        "Mouse            olhar",
        "Botao esquerdo   atirar",
        "W A S D          mover",
        "Shift / Ctrl     subir / descer",
        "P                pausar",
        "M                ligar / desligar o som",
        "Setas < e >      sensibilidade do mouse",
        "F                tela cheia",
        "Esc              sair",
        "",
        "Pressione ENTER para comecar",
    };

    const float lineheight = TextRendering_LineHeight(window);
    const float x = -0.9f;
    float y = 0.5f;

    TextRendering_PrintString(window, GAME_TITLE, x, y, 1.6f);
    y -= 2.5f*lineheight;

    for (const char* line : lines)
    {
        TextRendering_PrintString(window, line, x, y);
        y -= 1.4f*lineheight;
    }

    y -= lineheight;
    TextRendering_PrintString(window, DescribeSettings(screen.settings), x, y);
    if (screen.record > 0)
    {
        TextRendering_PrintString(window, "Recorde: " + std::to_string(screen.record), x, y - 2.0f*lineheight, 1.3f);
    }
}

static const char* GameOverMessage(GameOver reason)
{
    switch (reason)
    {
        case GameOver::Victory:        return "Voce salvou a Terra! :D";
        case GameOver::EarthShot:      return "Voce destruiu a Terra :/";
        case GameOver::EarthDestroyed: return "A Terra foi destruida :(";
        case GameOver::PlayerHit:      return "E morreu :(";
        case GameOver::None:           break;
    }
    return "";
}

static void DrawGameOver(GLFWwindow* window, const Player& player, const Screen& screen)
{
    const float lineheight = TextRendering_LineHeight(window);
    PrintCentered(window, GameOverMessage(player.gameOver), 4.0f*lineheight, 2.0f);

    PrintCentered(window, "Pontos: " + std::to_string(player.score), 1.0f*lineheight, 1.6f);
    PrintCentered(window, screen.newRecord ? "Novo recorde!" : "Recorde: " + std::to_string(screen.record), -1.0f*lineheight, 1.3f);
    PrintCentered(window, "Asteroides destruidos: " + std::to_string(player.asteroids_destroyed)
                        + "   Vacas: " + std::to_string(player.cows_destroyed), -3.0f*lineheight, 1.0f);

    PrintCentered(window, "ENTER para jogar de novo, ESC para sair", -6.0f*lineheight, 1.0f);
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
    PrintRight(window, "Versao " GAME_VERSION, -1.0f + lineheight);

    if (!screen.started)
    {
        DrawStartScreen(window, screen);
        return;
    }

    if (player.state)
    {
        DrawAlerts(window, game, scene_to_screen);

        int width, height;
        glfwGetWindowSize(window, &width, &height);
        BeginShapes(width, height);
        DrawCrosshair(game);
        EndShapes();

        DrawPhase(window, game);
        DrawCounters(window, player);
    }
    else
    {
        DrawGameOver(window, player, screen);
    }

    if (screen.paused)
    {
        TextRendering_PrintString(window, "Pausado", -1.0f, 1.0f - lineheight);
    }
}
