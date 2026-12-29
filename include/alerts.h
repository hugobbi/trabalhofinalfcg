#pragma once

#include <GLFW/glfw3.h>
#include <glm/mat4x4.hpp>

#include "game.h"

// Avisos do que está para atingir a Terra: cantos em volta de quem está perto, e
// uma seta na borda da tela quando o mais urgente está fora de vista.
// "scene_to_screen" vem de SceneToScreen(), em render.h.
void DrawAlerts(GLFWwindow* window, const Game& game, const glm::mat4& scene_to_screen);
