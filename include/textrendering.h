#pragma once

#include <string>

#include <GLFW/glfw3.h>

// Texto na tela. As posições vão de -1 a +1, da esquerda para a direita e de
// baixo para cima. A fonte só tem letras sem acento.

// Prepara a fonte e os shaders do texto. Chame uma vez, depois de abrir a janela.
void TextRendering_Init();

// Escreve uma frase a partir da posição (x, y)
void TextRendering_PrintString(GLFWwindow* window, const std::string& str, float x, float y, float scale = 1.0f);

// Altura de uma linha e largura de uma letra em escala 1
float TextRendering_LineHeight(GLFWwindow* window);
float TextRendering_CharWidth(GLFWwindow* window);
