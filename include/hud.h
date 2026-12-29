#pragma once

#include <GLFW/glfw3.h>

#include "game.h"
#include "render.h"

// Desenha por cima da cena o que não faz parte dela: mira, contadores,
// mensagens e tela inicial.
void DrawHUD(GLFWwindow* window, const Game& game, const Screen& screen);
