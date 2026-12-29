// Testes das funções que não dependem de janela nem de OpenGL.
// Rode com: make teste

#include <cmath>
#include <cstdio>

#include "collisions.h"
#include "game.h"
#include "scene.h"

// =========================
// Ferramentas
// =========================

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
// Colisões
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
    confere(!raySphereCollision(raio(jogador, glm::vec3(0.0f, 0.0f, 1.0f)), terra), "raio-esfera: passa ao lado");
}

// =========================
// Curva de Bézier
// =========================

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

// =========================
// Regras do jogo
// =========================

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

// Partida nova, com limites de modelo parecidos com os reais
static Game partidaNova()
{
    Game jogo;
    jogo.asteroidBounds = { glm::vec3(0.12f, 0.10f, 0.15f), glm::vec3(-0.12f, -0.10f, -0.15f) };
    jogo.cowBounds = { glm::vec3(1.0f, 0.61f, 0.32f), glm::vec3(-1.0f, -0.61f, -0.32f) };
    resetGame(&jogo);
    return jogo;
}

static PlayerInput semComandos()
{
    PlayerInput entrada = {};
    entrada.view = glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);
    return entrada;
}

static void testaMovimento()
{
    const float dt = 0.1f;
    const glm::vec4 inicio = partidaNova().player.geometry.position;

    Game reto = partidaNova();
    PlayerInput entrada = semComandos();
    entrada.forward = true;
    updateGame(&reto, entrada, dt);
    const float passo = glm::length(reto.player.geometry.position - inicio);
    confere(std::fabs(passo - PLAYER_SPEED*dt) < 1e-5f, "movimento: anda na velocidade do jogador");

    Game diagonal = partidaNova();
    entrada.right = true;
    updateGame(&diagonal, entrada, dt);
    confere(std::fabs(glm::length(diagonal.player.geometry.position - inicio) - passo) < 1e-5f, "movimento: a diagonal tem a mesma velocidade");

    Game oposto = partidaNova();
    entrada = semComandos();
    entrada.left = entrada.right = true;
    updateGame(&oposto, entrada, dt);
    confere(glm::length(oposto.player.geometry.position - inicio) < 1e-6f, "movimento: teclas opostas se anulam");

    // Da posição inicial, andar na direção da Terra acaba parando antes dela
    Game contraTerra = partidaNova();
    entrada = semComandos();
    entrada.forward = true;
    entrada.view = glm::normalize(ORIGIN - inicio);
    for (int i = 0; i < 100; i++)
    {
        updateGame(&contraTerra, entrada, dt);
    }
    confere(!rectangleSphereCollision(contraTerra.player.geometry, contraTerra.scene.earth.geometry), "movimento: não entra na Terra");
}

static void testaTiro()
{
    const float dt = 1.0f/60;
    Game jogo = partidaNova();
    const glm::vec4 posicao = jogo.player.geometry.position + glm::vec4(0.0f, 0.0f, 5.0f, 0.0f);
    createAsteroid(&jogo.scene, posicao, jogo.asteroidBounds.max, jogo.asteroidBounds.min);

    PlayerInput entrada = semComandos();
    entrada.shoot = true;
    updateGame(&jogo, entrada, dt);
    confere(jogo.scene.asteroids.empty() && jogo.player.asteroids_destroyed == 1, "tiro: destrói o asteroide na mira");
    confere(jogo.player.ammo == INITIAL_AMMO - 1 + AMMO_PER_ASTEROID, "tiro: gasta uma munição e ganha a do asteroide");

    updateGame(&jogo, entrada, dt);
    confere(jogo.player.ammo == INITIAL_AMMO - 1 + AMMO_PER_ASTEROID, "tiro: segurar o botão não atira de novo");

    Game terra = partidaNova();
    entrada.view = glm::normalize(ORIGIN - terra.player.geometry.position);
    updateGame(&terra, entrada, dt);
    confere(terra.player.gameOver == GameOver::EarthShot, "tiro: acertar a Terra encerra o jogo");
}

static void testaPartidaSemJogar()
{
    Game jogo = partidaNova();
    const float dt = 1.0f/60;
    for (int quadro = 0; quadro < 60*60; quadro++)
    {
        updateGame(&jogo, semComandos(), dt);
    }
    confere(jogo.player.gameOver == GameOver::EarthDestroyed, "partida: sem defesa, a Terra é destruída");
    confere(jogo.scene.asteroids.size() <= ASTEROID_MAX_NUM, "partida: respeita o limite de asteroides");

    // A vaca aparece mesmo para quem destrói todos os asteroides
    resetGame(&jogo);
    float primeiraVaca = -1.0f;
    for (int quadro = 0; quadro < 60*30 && primeiraVaca < 0.0f; quadro++)
    {
        updateGame(&jogo, semComandos(), dt);
        jogo.scene.asteroids.clear();
        if (!jogo.scene.cows.empty())
        {
            primeiraVaca = jogo.time;
        }
    }
    confere(std::fabs(primeiraVaca - COW_INTERVAL) < 0.1f, "partida: a vaca surge no tempo certo");

    jogo.scene.cows.clear();
    updateGame(&jogo, semComandos(), dt);
    confere(jogo.scene.cows.empty(), "partida: a próxima vaca espera o intervalo");

    resetGame(&jogo);
    confere(jogo.player.state && jogo.player.ammo == INITIAL_AMMO && jogo.scene.asteroids.empty() && jogo.scene.cows.empty(), "partida: recomeça do zero");
}

// =========================
// Programa principal
// =========================

int main()
{
    testaCaixaEsfera();
    testaCaixaCaixa();
    testaRaios();
    testaBezier();
    testaFimDeJogo();
    testaMovimento();
    testaTiro();
    testaPartidaSemJogar();

    printf("%d de %d testes passaram\n", g_total - g_falhas, g_total);
    return g_falhas == 0 ? 0 : 1;
}
