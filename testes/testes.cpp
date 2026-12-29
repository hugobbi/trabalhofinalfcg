// Testes das funções que não dependem de janela nem de OpenGL.
// Rode com: make teste

#include <cmath>
#include <cstdio>

#include "collisions.h"
#include "scene.h"

static int g_falhas = 0;
static int g_total = 0;

static void confere(bool condicao, const char* descricao)
{
    g_total++;
    if (!condicao)
    {
        g_falhas++;
        printf("FALHOU: %s\n", descricao);
    }
}

static Rectangle caixa(glm::vec3 centro, glm::vec3 metade)
{
    Rectangle r;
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
    const Rectangle jogador = caixa(glm::vec3(0.0f), glm::vec3(0.05f));
    const glm::vec3 asteroide(0.12f, 0.10f, 0.15f);

    const Rectangle perto = caixa(glm::vec3(0.08f), asteroide);
    confere(rectangleRectangleCollision(perto, jogador), "caixa-caixa: sobrepostas");
    confere(rectangleRectangleCollision(jogador, perto), "caixa-caixa: a ordem não importa");

    // Só as quinas se sobrepõem, caso que a versão antiga perdia
    confere(rectangleRectangleCollision(caixa(glm::vec3(0.16f, 0.14f, 0.19f), asteroide), jogador), "caixa-caixa: quina");
    confere(!rectangleRectangleCollision(caixa(glm::vec3(0.18f, 0.0f, 0.0f), asteroide), jogador), "caixa-caixa: separadas em um eixo");
}

static void testaRaios()
{
    const Rectangle alvo = caixa(glm::vec3(0.0f, 0.0f, 10.0f), glm::vec3(1.0f));
    confere(rayRectangleCollision(raio(glm::vec3(0.1f, 0.1f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)), alvo), "raio-caixa: acerta");
    confere(!rayRectangleCollision(raio(glm::vec3(0.1f, 0.1f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f)), alvo), "raio-caixa: caixa atrás do raio");
    confere(!rayRectangleCollision(raio(glm::vec3(3.0f, 0.1f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)), alvo), "raio-caixa: passa ao lado");

    const Sphere terra = esfera(glm::vec3(0.0f), 1.0f);
    const glm::vec3 jogador(-1.3f, 0.8f, 0.7f);
    confere(raySphereCollision(raio(jogador, -jogador), terra), "raio-esfera: acerta");
    confere(!raySphereCollision(raio(jogador, jogador), terra), "raio-esfera: esfera atrás do raio");
    confere(!raySphereCollision(raio(jogador, glm::vec3(0.0f, 0.0f, 1.0f)), terra), "raio-esfera: passa ao lado");
}

static void testaBezier()
{
    Scene cena;
    createCow(&cena, glm::vec3(1.0f), glm::vec3(-1.0f), 4.0f);
    Cow vaca = cena.cows[0];

    vaca.t = 0.0f;
    confere(glm::length(calculateCowPositionBezier(vaca) - vaca.bezierPoints[0]) < 1e-4f, "bezier: começa no primeiro ponto");
    vaca.t = 1.0f;
    confere(glm::length(calculateCowPositionBezier(vaca) - vaca.bezierPoints[3]) < 1e-4f, "bezier: termina no último ponto");

    vaca.t = 0.3f;
    const float a = 0.7f, b = 0.3f;
    const glm::vec4 bernstein = a*a*a*vaca.bezierPoints[0] + 3*a*a*b*vaca.bezierPoints[1]
                              + 3*a*b*b*vaca.bezierPoints[2] + b*b*b*vaca.bezierPoints[3];
    confere(glm::length(calculateCowPositionBezier(vaca) - bernstein) < 1e-4f, "bezier: igual à forma de Bernstein");
}

static void testaFimDeJogo()
{
    Player jogador;
    jogador.state = true;
    jogador.gameOver = GameOver::None;

    endGame(&jogador, GameOver::PlayerHit);
    endGame(&jogador, GameOver::EarthDestroyed);
    confere(!jogador.state, "fim de jogo: jogador deixa de estar vivo");
    confere(jogador.gameOver == GameOver::PlayerHit, "fim de jogo: vale o primeiro motivo");
}

int main()
{
    testaCaixaEsfera();
    testaCaixaCaixa();
    testaRaios();
    testaBezier();
    testaFimDeJogo();

    printf("%d de %d testes passaram\n", g_total - g_falhas, g_total);
    return g_falhas == 0 ? 0 : 1;
}
