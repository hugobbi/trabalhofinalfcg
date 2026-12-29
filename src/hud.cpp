#include <cstdio>
#include <string>

#include "hud.h"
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
    PrintLeft(window, "Municao : " + std::to_string(player.ammo), -1.0f + 3.2f*lineheight, 1.3f);
    PrintLeft(window, "Vacas destruidas: " + std::to_string(player.cows_destroyed), -1.0f + 2.2f*lineheight, 1.3f);
    PrintLeft(window, "Asteroides destruidos: " + std::to_string(player.asteroids_destroyed), -1.0f + lineheight, 1.3f);
}

// =========================
// Mensagens
// =========================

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

    TextRendering_PrintString(window, GAME_TITLE, x, y, 1.6f);
    y -= 2.5f*lineheight;

    for (const char* line : lines)
    {
        TextRendering_PrintString(window, line, x, y);
        y -= 1.4f*lineheight;
    }
}

static const char* GameOverMessage(GameOver reason)
{
    switch (reason)
    {
        case GameOver::EarthShot:      return "Voce destruiu a Terra :/";
        case GameOver::EarthDestroyed: return "A Terra foi destruida :(";
        case GameOver::PlayerHit:      return "E morreu :(";
        case GameOver::None:           break;
    }
    return "";
}

static void DrawGameOver(GLFWwindow* window, GameOver reason)
{
    const float lineheight = TextRendering_LineHeight(window);
    PrintCentered(window, GameOverMessage(reason), 0.0f, 2.0f);
    PrintCentered(window, "Obrigado por jogar! ENTER para jogar de novo, ESC para sair", -1.5f*lineheight, 1.0f);
}

// =========================
// Tudo junto
// =========================

void DrawHUD(GLFWwindow* window, const Game& game, const Screen& screen)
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
        DrawStartScreen(window);
        return;
    }

    if (player.state)
    {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        DrawCrosshair(width, height);
    }
    else
    {
        DrawGameOver(window, player.gameOver);
    }

    if (screen.paused)
    {
        TextRendering_PrintString(window, "Pausado", -1.0f, 1.0f - lineheight);
    }

    DrawCounters(window, player);
}
