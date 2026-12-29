#pragma once

#include <GLFW/glfw3.h>

#include "game.h"
#include "render.h"

// Desenha por cima da cena o que não faz parte dela: mira, avisos, contadores,
// mensagens e tela inicial. "scene_to_screen" vem de SceneToScreen().
void DrawHUD(GLFWwindow* window, const Game& game, const Screen& screen, const glm::mat4& scene_to_screen);
