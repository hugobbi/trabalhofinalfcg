#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

// Formas planas por cima da cena: mira, setas, barras e fundos. As medidas são
// nas unidades da janela, as mesmas do texto, com a origem no centro da tela, X
// para a direita e Y para cima. Assim tudo tem o mesmo tamanho em telas Retina.

typedef glm::vec4 Color; // vermelho, verde, azul e opacidade, de 0 a 1

// Prepara os shaders e as formas. Chame uma vez, depois de abrir a janela.
void InitShapes();

// Chame antes e depois de desenhar formas. As medidas são as da janela.
void BeginShapes(float width, float height);
void EndShapes();

// Desenham uma forma que ocupa de -1 a +1 em cada eixo, levada ao seu lugar
// pela matriz dada. O triângulo aponta para +X.
void DrawSquare(const glm::mat4& transform, const Color& color);
void DrawTriangle(const glm::mat4& transform, const Color& color);

// Retângulo sem rotação, dado pelo centro e pelo tamanho
void DrawRectangle(float x, float y, float width, float height, const Color& color);
