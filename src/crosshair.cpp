#define _USE_MATH_DEFINES // M_PI não existe em todo compilador sem isto
#include <algorithm>
#include <cmath>

#include "crosshair.h"
#include "matrices.h"
#include "shapes.h"

#define BAR_LENGTH 9.0f
#define BAR_WIDTH 2.0f
#define OUTLINE 1.0f          // contorno escuro, para a mira aparecer sobre as nuvens
#define RECHARGE_Y (-30.0f)
#define HIT_MARK_DURATION 0.25f // segundos

static const Color g_white = Color(1.0f, 1.0f, 1.0f, 0.95f);
static const Color g_green = Color(0.30f, 1.0f, 0.40f, 1.0f);
static const Color g_red   = Color(1.0f, 0.25f, 0.20f, 1.0f);
static const Color g_gray  = Color(0.60f, 0.60f, 0.60f, 0.80f);
static const Color g_track = Color(0.35f, 0.35f, 0.35f, 0.80f);
static const Color g_dark  = Color(0.0f, 0.0f, 0.0f, 0.55f);

// Quatro traços em volta do centro, que fica livre para se ver o alvo. "gap" é
// a distância do centro até onde os traços começam.
static void DrawBars(float gap, float length, float angle, const Color& color)
{
    const float outlines[] = { OUTLINE, 0.0f };
    for (float outline : outlines)
    {
        for (int i = 0; i < 4; ++i)
        {
            DrawSquare(Matrix_Rotate_Z(angle + i*M_PI_2)
                     * Matrix_Translate(gap + length/2, 0.0f, 0.0f)
                     * Matrix_Scale(length/2 + outline, BAR_WIDTH/2 + outline, 1.0f),
                       outline > 0.0f ? g_dark : color);
        }
    }
}

// Barra que se enche enquanto o próximo tiro não vem
static void DrawRecharge(float progress)
{
    const float width = 44.0f;
    DrawRectangle(0.0f, RECHARGE_Y, width + 2*OUTLINE, 4.0f + 2*OUTLINE, g_dark);
    DrawRectangle(0.0f, RECHARGE_Y, width, 4.0f, g_track);
    DrawRectangle((progress - 1.0f)*width/2, RECHARGE_Y, progress*width, 4.0f, g_white);
}

void DrawCrosshair(const Game& game)
{
    if (game.player.ammo == 0)
    {
        DrawBars(9.0f, BAR_LENGTH, 0.0f, g_gray);
        DrawRecharge(rechargeProgress(game));
        return;
    }

    // Além da cor, a forma também muda: fecha sobre um alvo e vira um X sobre a
    // Terra, onde não se deve atirar
    switch (hitInSight(game).target)
    {
        case Target::Asteroid:
        case Target::Cow:
            DrawBars(4.0f, BAR_LENGTH, 0.0f, g_green);
            break;
        case Target::Earth:
            DrawBars(1.0f, BAR_LENGTH, M_PI_4, g_red);
            break;
        case Target::Nothing:
            DrawBars(6.0f, BAR_LENGTH, 0.0f, g_white);
            break;
    }

    // Confirmação do acerto: traços na diagonal, que se afastam e somem
    const float since_hit = game.time - game.lastHitTime;
    if (since_hit < HIT_MARK_DURATION)
    {
        const float progress = since_hit / HIT_MARK_DURATION;
        Color color = g_white;
        color.a = 1.0f - progress;
        DrawBars(14.0f + 8.0f*progress, 7.0f, M_PI_4, color);
    }
}
