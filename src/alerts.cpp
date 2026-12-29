#define _USE_MATH_DEFINES // M_PI não existe em todo compilador sem isto
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <glm/geometric.hpp>
#include <glm/vec2.hpp>

#include "alerts.h"
#include "matrices.h"
#include "shapes.h"
#include "textrendering.h"
#include "threats.h"

#define NEAR_SECONDS 6.0f     // a partir daqui, o objeto é marcado
#define CRITICAL_SECONDS 3.0f // a partir daqui, a marca fica vermelha e pisca
#define EDGE_MARGIN 70.0f     // da seta até a borda da tela
#define ARROW_SIZE 11.0f

static const Color g_outline = Color(0.0f, 0.0f, 0.0f, 0.55f);

// Onde uma ameaça aparece, nas unidades de shapes.h
struct ScreenPosition
{
    bool visible;
    glm::vec2 point;
    float radius; // tamanho aparente
};

// =========================
// Posição na tela
// =========================

static ScreenPosition Locate(const Threat& threat, const glm::mat4& scene_to_screen, const glm::vec2& half)
{
    const glm::vec4 clip = scene_to_screen * threat.position;

    ScreenPosition position = {};
    position.visible = clip.w > 0.0f && std::fabs(clip.x) < clip.w && std::fabs(clip.y) < clip.w;
    if (position.visible)
    {
        // A segunda linha da matriz leva a altura na cena para a altura na tela
        const float scale = glm::length(glm::vec3(scene_to_screen[0][1], scene_to_screen[1][1], scene_to_screen[2][1]));
        position.point = glm::vec2(clip) * half / clip.w;
        position.radius = threat.radius * scale * half.y / clip.w;
    }
    return position;
}

// Para onde levar o mouse até a ameaça aparecer: o quanto falta girar para o
// lado e para cima. A câmera não passa por cima da cabeça, então o que está
// atrás do jogador se procura pelos lados.
static glm::vec2 TurnToward(const Threat& threat, const Player& player)
{
    const glm::vec4 view = player.direction / norm(player.direction);
    glm::vec4 target = threat.position - player.geometry.position;
    target = target / norm(target);

    const float turn = std::atan2(target.x, target.z) - std::atan2(view.x, view.z);
    const float right = -std::remainder(turn, 2.0f*(float)M_PI); // pelo lado mais curto
    const float up = std::asin(target.y) - std::asin(view.y);
    return glm::normalize(glm::vec2(right, up));
}

// Ponto perto da borda da tela, na direção dada a partir do centro
static glm::vec2 EdgePoint(const glm::vec2& toward, const glm::vec2& half)
{
    const float reach_x = (half.x - EDGE_MARGIN) / std::max(std::fabs(toward.x), 0.001f);
    const float reach_y = (half.y - EDGE_MARGIN) / std::max(std::fabs(toward.y), 0.001f);
    return std::min(reach_x, reach_y) * toward;
}

// =========================
// Marcas
// =========================

// Amarelo e, quando falta pouco, um vermelho que pisca. O tempo é o da partida,
// então a marca para de piscar com o jogo pausado.
static Color AlertColor(const Threat& threat, float time)
{
    if (threat.seconds > CRITICAL_SECONDS)
    {
        return Color(1.0f, 0.80f, 0.25f, 0.90f);
    }
    return Color(1.0f, 0.25f, 0.20f, 0.75f + 0.25f*std::sin(12.0f*time));
}

// Quatro cantos de um quadrado em volta do alvo, com contorno escuro
static void DrawCorners(const glm::vec2& center, float size, const Color& color)
{
    const float length = 7.0f;
    for (float outline = 1.0f; outline >= 0.0f; outline -= 1.0f)
    {
        const Color& layer = outline > 0.0f ? g_outline : color;
        const float width = 2.0f + 2.0f*outline;
        for (int corner = 0; corner < 4; ++corner)
        {
            const float x = corner % 2 == 0 ? -1.0f : 1.0f;
            const float y = corner / 2 == 0 ? -1.0f : 1.0f;
            DrawRectangle(center.x + x*(size - length/2), center.y + y*size, length + width, width, layer);
            DrawRectangle(center.x + x*size, center.y + y*(size - length/2), width, length + width, layer);
        }
    }
}

// Seta que aponta na direção dada, com contorno escuro
static void DrawArrow(const glm::vec2& point, const glm::vec2& toward, const Color& color)
{
    for (float outline = 2.0f; outline >= 0.0f; outline -= 2.0f)
    {
        const float size = ARROW_SIZE + outline;
        DrawTriangle(Matrix_Translate(point.x, point.y, 0.0f)
                   * Matrix_Rotate_Z(std::atan2(toward.y, toward.x))
                   * Matrix_Scale(size, 0.8f*size, 1.0f), outline > 0.0f ? g_outline : color);
    }
}

// Seta na borda da tela, com os segundos até o impacto ao lado
static void DrawDirection(GLFWwindow* window, const Game& game, const Threat& threat, const glm::vec2& half)
{
    const glm::vec2 toward = TurnToward(threat, game.player);
    const glm::vec2 edge = EdgePoint(toward, half);
    BeginShapes(2.0f*half.x, 2.0f*half.y);
    DrawArrow(edge, toward, AlertColor(threat, game.time));
    EndShapes();

    const std::string text = std::to_string((int)std::ceil(threat.seconds)) + " s";
    const glm::vec2 center = (edge - 34.0f*toward) / half;
    const float width = text.size() * TextRendering_CharWidth(window);
    const float height = 0.5f*TextRendering_LineHeight(window);
    TextRendering_PrintString(window, text, center.x - width/2, center.y - height/2);
}

// =========================
// Tudo junto
// =========================

void DrawAlerts(GLFWwindow* window, const Game& game, const glm::mat4& scene_to_screen)
{
    const std::vector<Threat> threats = findThreats(game.scene);
    if (threats.empty())
    {
        return;
    }

    int width, height;
    glfwGetWindowSize(window, &width, &height);
    const glm::vec2 half = 0.5f*glm::vec2(width, height);

    BeginShapes(width, height);
    for (const Threat& threat : threats)
    {
        const ScreenPosition position = Locate(threat, scene_to_screen, half);
        if (position.visible && threat.seconds < NEAR_SECONDS)
        {
            DrawCorners(position.point, std::max(position.radius, 10.0f) + 5.0f, AlertColor(threat, game.time));
        }
    }
    EndShapes();

    // Só uma seta, para o que é mais urgente: várias confundiriam
    if (!Locate(threats.front(), scene_to_screen, half).visible)
    {
        DrawDirection(window, game, threats.front(), half);
    }
}
