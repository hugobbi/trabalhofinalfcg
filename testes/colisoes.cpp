// Testes das intersecções entre caixas, esferas e raios

#include <cmath>

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include "collisions.h"
#include "confere.h"

// =========================
// Ferramentas
// =========================

static AABB caixa(glm::vec3 centro, glm::vec3 metade)
{
    AABB r;
    r.position = glm::vec4(centro, 1.0f);
    r.bboxmax = metade;
    r.bboxmin = -metade;
    return r;
}

static Sphere esfera(glm::vec3 centro, float raio)
{
    Sphere s;
    s.position = glm::vec4(centro, 1.0f);
    s.radius = raio;
    return s;
}

static Ray raio(glm::vec3 origem, glm::vec3 direcao)
{
    Ray r;
    r.initialPosition = glm::vec4(origem, 1.0f);
    r.direction = glm::vec4(glm::normalize(direcao), 0.0f);
    return r;
}

// =========================
// Testes
// =========================

static void testaCaixaEsfera()
{
    const Sphere terra = esfera(glm::vec3(0.0f), 1.0f);
    const glm::vec3 metade(0.05f);

    confere(rectangleSphereCollision(caixa(glm::vec3(0.0f, 1.04f, 0.0f), metade), terra), "caixa-esfera: encosta pela face");
    confere(!rectangleSphereCollision(caixa(glm::vec3(0.0f, 1.06f, 0.0f), metade), terra), "caixa-esfera: longe da face");
    // A versão antiga acusava colisão aqui, a 0,40 da superfície
    confere(!rectangleSphereCollision(caixa(glm::vec3(0.0f, 1.04f, 1.04f), metade), terra), "caixa-esfera: longe da aresta");
    confere(!rectangleSphereCollision(caixa(glm::vec3(0.8f), metade), terra), "caixa-esfera: longe da quina");
    confere(rectangleSphereCollision(caixa(glm::vec3(0.6f), metade), terra), "caixa-esfera: encosta pela quina");
}

static void testaCaixaCaixa()
{
    const AABB jogador = caixa(glm::vec3(0.0f), glm::vec3(0.05f));
    const glm::vec3 asteroide(0.12f, 0.10f, 0.15f);

    const AABB perto = caixa(glm::vec3(0.08f), asteroide);
    confere(rectangleRectangleCollision(perto, jogador), "caixa-caixa: sobrepostas");
    confere(rectangleRectangleCollision(jogador, perto), "caixa-caixa: a ordem não importa");

    // Só as quinas se sobrepõem, caso que a versão antiga perdia
    confere(rectangleRectangleCollision(caixa(glm::vec3(0.16f, 0.14f, 0.19f), asteroide), jogador), "caixa-caixa: quina");
    confere(!rectangleRectangleCollision(caixa(glm::vec3(0.18f, 0.0f, 0.0f), asteroide), jogador), "caixa-caixa: separadas em um eixo");
}

static void testaRaios()
{
    const AABB alvo = caixa(glm::vec3(0.0f, 0.0f, 10.0f), glm::vec3(1.0f));
    confere(rayRectangleCollision(raio(glm::vec3(0.1f, 0.1f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)), alvo), "raio-caixa: acerta");
    confere(!rayRectangleCollision(raio(glm::vec3(0.1f, 0.1f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f)), alvo), "raio-caixa: caixa atrás do raio");
    confere(!rayRectangleCollision(raio(glm::vec3(3.0f, 0.1f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)), alvo), "raio-caixa: passa ao lado");

    const Sphere terra = esfera(glm::vec3(0.0f), 1.0f);
    const glm::vec3 jogador(-1.3f, 0.8f, 0.7f);
    confere(raySphereCollision(raio(jogador, -jogador), terra), "raio-esfera: acerta");
    confere(!raySphereCollision(raio(jogador, jogador), terra), "raio-esfera: esfera atrás do raio");

    glm::vec4 entrada;
    raySphereCollision(raio(glm::vec3(0.5f, 0.0f, 9.0f), glm::vec3(0.0f, 0.0f, -1.0f)), terra, &entrada);
    confere(glm::length(entrada - glm::vec4(0.5f, 0.0f, std::sqrt(0.75f), 1.0f)) < 1e-5f, "raio-esfera: ponto de entrada");
    confere(!raySphereCollision(raio(jogador, glm::vec3(0.0f, 0.0f, 1.0f)), terra), "raio-esfera: passa ao lado");
}

void testaColisoes()
{
    testaCaixaEsfera();
    testaCaixaCaixa();
    testaRaios();
}
