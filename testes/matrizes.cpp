// As matrizes do projeto comparadas com as da GLM. A disciplina pede que o jogo
// use as próprias, então a GLM só aparece aqui, como gabarito.

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "confere.h"
#include "matrices.h"

static bool iguais(const glm::mat4& a, const glm::mat4& b)
{
    for (int coluna = 0; coluna < 4; ++coluna)
    {
        for (int linha = 0; linha < 4; ++linha)
        {
            if (!quaseIgual(a[coluna][linha], b[coluna][linha]))
            {
                return false;
            }
        }
    }
    return true;
}

static void testaTransformacoes()
{
    const glm::mat4 identidade(1.0f);
    const glm::vec3 t(1.5f, -2.0f, 0.25f);
    const float angulo = 0.7f;

    confere(iguais(Matrix_Identity(), identidade), "matrizes: identidade");
    confere(iguais(Matrix_Translate(t.x, t.y, t.z), glm::translate(identidade, t)), "matrizes: translação");
    confere(iguais(Matrix_Scale(t.x, t.y, t.z), glm::scale(identidade, t)), "matrizes: escala");
    confere(iguais(Matrix_Rotate_X(angulo), glm::rotate(identidade, angulo, glm::vec3(1, 0, 0))), "matrizes: rotação em X");
    confere(iguais(Matrix_Rotate_Y(angulo), glm::rotate(identidade, angulo, glm::vec3(0, 1, 0))), "matrizes: rotação em Y");
    confere(iguais(Matrix_Rotate_Z(angulo), glm::rotate(identidade, angulo, glm::vec3(0, 0, 1))), "matrizes: rotação em Z");
    confere(iguais(Matrix_Rotate(angulo, glm::vec4(t, 0.0f)), glm::rotate(identidade, angulo, t)), "matrizes: rotação em um eixo qualquer");
}

static void testaVetores()
{
    const glm::vec4 u(1.0f, 2.0f, 3.0f, 0.0f);
    const glm::vec4 v(-2.0f, 0.5f, 4.0f, 0.0f);

    confere(quaseIgual(norm(u), glm::length(u)), "vetores: norma");
    confere(quaseIgual(dotproduct(u, v), glm::dot(u, v)), "vetores: produto escalar");
    confere(glm::vec3(crossproduct(u, v)) == glm::cross(glm::vec3(u), glm::vec3(v)), "vetores: produto vetorial");
}

static void testaAlinhamento()
{
    const glm::vec4 direcao(3.0f, 1.0f, -2.0f, 0.0f);
    const glm::vec4 cima(0.0f, 1.0f, 0.0f, 0.0f);
    const glm::mat4 rotacao = Matrix_Align_X(direcao, cima);
    confere(glm::length(rotacao[0] - glm::normalize(direcao)) < 1e-5f, "alinhamento: +X vai para a direção");
    confere(iguais(rotacao * glm::transpose(rotacao), glm::mat4(1.0f)), "alinhamento: é uma rotação");
    confere(rotacao[1].y > 0.0f && quaseIgual(rotacao[2].y, 0.0f), "alinhamento: sem inclinar para os lados");
}

static void testaCamera()
{
    const glm::vec3 posicao(-1.3f, 0.8f, 0.7f);
    const glm::vec3 alvo(2.0f, -1.0f, 5.0f);
    const glm::vec3 cima(0.0f, 1.0f, 0.0f);
    const glm::mat4 view = Matrix_Camera_View(glm::vec4(posicao, 1.0f), glm::vec4(alvo - posicao, 0.0f), glm::vec4(cima, 0.0f));
    confere(iguais(view, glm::lookAt(posicao, alvo, cima)), "câmera: matriz View");

    // Na nossa convenção, os planos ficam em Z negativo, à frente da câmera
    const float fov = 1.0f, proporcao = 16.0f/9.0f, perto = 0.5f, longe = 25.0f;
    confere(iguais(Matrix_Perspective(fov, proporcao, -perto, -longe), glm::perspective(fov, proporcao, perto, longe)), "câmera: projeção perspectiva");
}

void testaMatrizes()
{
    testaTransformacoes();
    testaVetores();
    testaAlinhamento();
    testaCamera();
}
