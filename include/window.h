#pragma once

#include <GLFW/glfw3.h>

// Janela do sistema operacional e o que chega por ela: teclado e mouse.

// O que o jogador fez desde a última leitura. Quem preenche são as funções
// chamadas pela GLFW, em window.cpp. Quem lê é o laço principal, em main.cpp.
struct Controls
{
    // Valem enquanto a tecla ou o botão está apertado
    bool forward;
    bool backward;
    bool left;
    bool right;
    bool up;
    bool down;
    bool shoot;

    // Valem uma vez por toque, até ClearEvents()
    bool clicked;       // o clique pode ter terminado antes da leitura
    bool start;
    bool pause;
    bool escape;
    bool lostFocus;     // o jogador passou para outra janela
    bool toggleInfo;
    bool toggleSound;
    bool toggleFullScreen;
    bool reloadShaders;
    int sensitivity;    // quantos pontos mudar na sensibilidade do mouse

    // Deslocamento do mouse, até ClearEvents()
    float mouseX;
    float mouseY;
};

// Abre a janela, com OpenGL 3.3 pronta para uso, e passa a anotar em
// "controls" o que o jogador fizer. Encerra o programa se não conseguir.
GLFWwindow* OpenWindow(Controls* controls);

// Prende o mouse, que gira a câmera sem sair da janela, ou devolve o cursor
void CaptureMouse(GLFWwindow* window, bool capture);

// Alterna entre a janela e a tela cheia, no monitor onde a janela está
void ToggleFullScreen(GLFWwindow* window);

// Esquece os toques e o movimento do mouse que já foram lidos
void ClearEvents(Controls* controls);
