// Testes das regras do jogo, com partidas simuladas quadro a quadro

#include <cstdio>

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <glm/common.hpp>
#include <glm/vector_relational.hpp>

#include "collisions.h"
#include "confere.h"
#include "files.h"
#include "game.h"
#include "record.h"
#include "scene.h"
#include "settings.h"
#include "threats.h"

// =========================
// Ferramentas
// =========================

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

// =========================
// Testes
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

    // O focinho, no eixo X do modelo, aponta para onde a vaca vai logo depois
    bool aponta = true, emPe = true, cabe = true;
    for (float t = 0.0f; t < 0.99f; t += 0.05f)
    {
        vaca.t = t;
        placeCow(&vaca);
        const glm::mat4 rotacao = calculateCowOrientation(vaca);
        Cow depois = vaca;
        depois.t += 0.001f;
        const glm::vec4 rumo = glm::normalize(calculateCowPositionBezier(depois) - vaca.geometry.position);
        aponta = aponta && glm::dot(rotacao * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f), rumo) > 0.999f;
        emPe = emPe && (rotacao * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f)).y > 0.0f;

        // As oito quinas do modelo virado ficam dentro da caixa de colisão
        for (int quina = 0; quina < 8; ++quina)
        {
            const glm::vec3 sinal(quina & 1 ? 1 : -1, quina & 2 ? 1 : -1, quina & 4 ? 1 : -1);
            const glm::vec3 ponto = glm::vec3(rotacao * glm::vec4(sinal * vaca.halfSize, 0.0f));
            cabe = cabe && glm::all(glm::lessThanEqual(glm::abs(ponto), vaca.geometry.bboxmax + 1e-4f));
        }
    }
    confere(aponta, "vaca: virada para onde anda");
    confere(emPe, "vaca: nunca de cabeça para baixo");
    confere(cabe, "vaca: a caixa de colisão acompanha a rotação");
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

static void testaMovimento()
{
    const float dt = 0.1f;
    const glm::vec4 inicio = partidaNova().player.geometry.position;

    Game reto = partidaNova();
    PlayerInput entrada = semComandos();
    entrada.forward = true;
    updateGame(&reto, entrada, dt);
    const float passo = glm::length(reto.player.geometry.position - inicio);
    confere(quaseIgual(passo, PLAYER_SPEED*dt), "movimento: anda na velocidade do jogador");

    Game diagonal = partidaNova();
    entrada.right = true;
    updateGame(&diagonal, entrada, dt);
    confere(quaseIgual(glm::length(diagonal.player.geometry.position - inicio), passo), "movimento: a diagonal tem a mesma velocidade");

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
    createAsteroid(&jogo.scene, posicao, jogo.asteroidBounds.max, jogo.asteroidBounds.min, 1.0f);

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
    confere(terra.player.state && terra.scene.earth.lives == EARTH_LIVES - 1, "tiro: acertar a Terra tira uma vida dela");
    confere(terra.events.earthHit && terra.player.score == 0, "tiro: acertar a Terra não dá pontos");
}

static void testaVidasDaTerra()
{
    // Cada impacto tira uma vida, e o último encerra a partida
    Game jogo = partidaNova();
    for (int impacto = 1; impacto <= EARTH_LIVES; ++impacto)
    {
        createAsteroid(&jogo.scene, glm::vec4(0.0f, 0.0f, 1.0f, 1.0f), jogo.asteroidBounds.max, jogo.asteroidBounds.min, 1.0f);
        updateGame(&jogo, semComandos(), 1.0f/60);
        confere(jogo.scene.earth.lives == EARTH_LIVES - impacto && jogo.player.state == (impacto < EARTH_LIVES), "vidas: cada impacto tira uma");
    }
    confere(jogo.player.gameOver == GameOver::EarthDestroyed && jogo.events.ended, "vidas: o último impacto encerra a partida");

    // Depois do fim, os asteroides continuam a cair ao fundo, mas nada mais conta
    createAsteroid(&jogo.scene, glm::vec4(0.0f, 0.0f, 1.0f, 1.0f), jogo.asteroidBounds.max, jogo.asteroidBounds.min, 1.0f);
    updateGame(&jogo, semComandos(), 1.0f/60);
    confere(jogo.scene.earth.lives == 0 && !jogo.events.earthHit, "vidas: não passam de zero");

    // O motivo é o do último impacto
    Game tiro = partidaNova();
    tiro.scene.earth.lives = 1;
    PlayerInput atira = semComandos();
    atira.shoot = true;
    atira.view = glm::normalize(ORIGIN - tiro.player.geometry.position);
    updateGame(&tiro, atira, 1.0f/60);
    confere(tiro.player.gameOver == GameOver::EarthShot, "vidas: um tiro também pode ser o último");

    resetGame(&tiro);
    confere(tiro.scene.earth.lives == EARTH_LIVES, "vidas: voltam na partida seguinte");
}

// O tiro para no primeiro objeto: o que está atrás dele não é atingido
static void testaTiroBarrado()
{
    const float dt = 1.0f/60;
    PlayerInput entrada = semComandos();
    entrada.shoot = true;

    Game fila = partidaNova();
    const glm::vec4 jogador = fila.player.geometry.position;
    createAsteroid(&fila.scene, jogador + glm::vec4(0.0f, 0.0f, 8.0f, 0.0f), fila.asteroidBounds.max, fila.asteroidBounds.min, 1.0f);
    createAsteroid(&fila.scene, jogador + glm::vec4(0.0f, 0.0f, 5.0f, 0.0f), fila.asteroidBounds.max, fila.asteroidBounds.min, 1.0f);
    updateGame(&fila, entrada, 0.0f);
    confere(fila.scene.asteroids.size() == 1 && fila.scene.asteroids[0].geometry.position.z > jogador.z + 7.0f, "tiro: só destrói o asteroide da frente");
    confere(fila.scene.lasers.size() == 1 && fila.scene.lasers[0].end.z < jogador.z + 5.0f, "tiro: o feixe para no alvo");
    updateGame(&fila, semComandos(), LASER_DURATION);
    confere(fila.scene.lasers.empty(), "tiro: o feixe some");

    Game terra = partidaNova();
    entrada.view = glm::normalize(ORIGIN - jogador);
    createAsteroid(&terra.scene, jogador + 0.4f*entrada.view, terra.asteroidBounds.max, terra.asteroidBounds.min, 1.0f);
    updateGame(&terra, entrada, dt);
    confere(terra.player.state && terra.player.asteroids_destroyed == 1, "tiro: um asteroide na frente protege a Terra");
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
    confere(quaseIgual(primeiraVaca, COW_INTERVAL, 0.1f), "partida: a vaca surge no tempo certo");

    jogo.scene.cows.clear();
    updateGame(&jogo, semComandos(), dt);
    confere(jogo.scene.cows.empty(), "partida: a próxima vaca espera o intervalo");

    resetGame(&jogo);
    confere(jogo.player.state && jogo.player.ammo == INITIAL_AMMO && jogo.scene.asteroids.empty() && jogo.scene.cows.empty(), "partida: recomeça do zero");
}

// Partida em que tudo é destruído assim que surge. Conta quantos asteroides
// surgem em cada fase.
static Game partidaPerfeita(int asteroidesPorFase[NUM_PHASES])
{
    Game jogo = partidaNova();
    while (jogo.player.state && jogo.time < 2*NUM_PHASES*PHASE_DURATION)
    {
        const int fase = currentPhase(jogo);
        updateGame(&jogo, semComandos(), 1.0f/60);
        asteroidesPorFase[fase - 1] += jogo.scene.asteroids.size();
        jogo.scene.asteroids.clear();
        jogo.scene.cows.clear();
    }
    return jogo;
}

static void testaFases()
{
    Game jogo = partidaNova();
    confere(currentPhase(jogo) == 1, "fases: começa na primeira");
    jogo.time = PHASE_DURATION + 0.1f;
    confere(currentPhase(jogo) == 2 && !phasesFinished(jogo), "fases: passa para a segunda no tempo certo");
    jogo.time = NUM_PHASES*PHASE_DURATION + 0.1f;
    confere(currentPhase(jogo) == NUM_PHASES && phasesFinished(jogo), "fases: termina na última");

    int asteroides[NUM_PHASES] = {};
    const Game perfeita = partidaPerfeita(asteroides);
    bool cresce = asteroides[0] > 0;
    for (int fase = 1; fase < NUM_PHASES; ++fase)
    {
        cresce = cresce && asteroides[fase] > asteroides[fase - 1];
    }
    confere(cresce, "fases: cada uma tem mais asteroides que a anterior");
    confere(perfeita.player.gameOver == GameOver::Victory, "vitória: quem destrói tudo vence");
    confere(quaseIgual(perfeita.time, NUM_PHASES*PHASE_DURATION, 0.1f), "vitória: vem no fim da última fase");

    // Com um asteroide ainda a caminho, a vitória espera
    Game faltaUm = partidaNova();
    faltaUm.time = NUM_PHASES*PHASE_DURATION;
    createAsteroid(&faltaUm.scene, glm::vec4(5.0f, 5.0f, 15.0f, 1.0f), faltaUm.asteroidBounds.max, faltaUm.asteroidBounds.min, 1.0f);
    updateGame(&faltaUm, semComandos(), 1.0f/60);
    confere(faltaUm.player.state && faltaUm.scene.asteroids.size() == 1, "vitória: espera o último asteroide, sem criar outros");
    faltaUm.scene.asteroids.clear();
    updateGame(&faltaUm, semComandos(), 1.0f/60);
    confere(faltaUm.player.gameOver == GameOver::Victory, "vitória: vem quando não resta nada");
}

static void testaPontuacao()
{
    const float dt = 1.0f/60;
    PlayerInput atira = semComandos();
    atira.shoot = true;

    // O mesmo tiro vale mais em uma fase mais avançada
    for (int fase = 1; fase <= 3; fase += 2)
    {
        Game jogo = partidaNova();
        jogo.time = jogo.lastAsteroidTime = jogo.lastCowTime = (fase - 1)*PHASE_DURATION + 1.0f;
        const glm::vec4 posicao = jogo.player.geometry.position + glm::vec4(0.0f, 0.0f, 5.0f, 0.0f);
        createAsteroid(&jogo.scene, posicao, jogo.asteroidBounds.max, jogo.asteroidBounds.min, 1.0f);
        updateGame(&jogo, atira, dt);
        confere(jogo.player.score == ASTEROID_POINTS*fase, "pontos: asteroide vale 10 vezes a fase");
    }

    Game jogo = partidaNova();
    createCow(&jogo.scene, jogo.cowBounds.max, jogo.cowBounds.min, 5.0f);
    atira.view = glm::normalize(jogo.scene.cows[0].bezierPoints[0] - jogo.player.geometry.position);
    updateGame(&jogo, atira, 0.0f);
    confere(jogo.player.score == COW_POINTS && jogo.player.ammo == INITIAL_AMMO - 1 + AMMO_PER_COW, "pontos: vaca vale 50 pontos e 5 tiros");

    // Quem já tem muita munição não passa do limite
    jogo = partidaNova();
    jogo.player.ammo = MAX_AMMO;
    createCow(&jogo.scene, jogo.cowBounds.max, jogo.cowBounds.min, 5.0f);
    updateGame(&jogo, atira, 0.0f);
    confere(jogo.player.cows_destroyed == 1 && jogo.player.ammo == MAX_AMMO, "munição: tem um limite");

    // Depois do fim de jogo, o botão não atira mais
    Game acabou = partidaNova();
    createAsteroid(&acabou.scene, acabou.player.geometry.position + glm::vec4(0.0f, 0.0f, 5.0f, 0.0f), acabou.asteroidBounds.max, acabou.asteroidBounds.min, 1.0f);
    endGame(&acabou.player, GameOver::PlayerHit);
    atira.view = glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);
    updateGame(&acabou, atira, dt);
    confere(acabou.scene.asteroids.size() == 1 && acabou.player.score == 0, "pontos: nada muda depois do fim de jogo");
}

static void testaExplosoes()
{
    const float dt = 1.0f/60;
    Game jogo = partidaNova();
    const glm::vec4 posicao = jogo.player.geometry.position + glm::vec4(0.0f, 0.0f, 5.0f, 0.0f);
    createAsteroid(&jogo.scene, posicao, jogo.asteroidBounds.max, jogo.asteroidBounds.min, 1.0f);
    PlayerInput atira = semComandos();
    atira.shoot = true;
    updateGame(&jogo, atira, dt);
    confere(jogo.scene.explosions.size() == 1 && jogo.scene.explosions[0].position == posicao, "explosão: aparece onde estava o asteroide");

    updateGame(&jogo, semComandos(), EXPLOSION_DURATION - 0.01f);
    confere(jogo.scene.explosions.size() == 1, "explosão: dura o tempo previsto");
    updateGame(&jogo, semComandos(), 0.02f);
    confere(jogo.scene.explosions.empty(), "explosão: some depois");

    // A do fim de jogo fica na superfície da Terra, e é uma só
    Game terra = partidaNova();
    atira.view = glm::normalize(ORIGIN - terra.player.geometry.position);
    updateGame(&terra, atira, dt);
    updateGame(&terra, atira, dt);
    confere(terra.scene.explosions.size() == 1 && quaseIgual(glm::length(terra.scene.explosions[0].position - ORIGIN), 1.0f), "explosão: na superfície da Terra");
}

static void testaEventos()
{
    const float dt = 1.0f/60;
    Game jogo = partidaNova();
    PlayerInput atira = semComandos();
    atira.shoot = true;

    updateGame(&jogo, atira, dt);
    confere(jogo.events.phaseStarted && jogo.events.shot && !jogo.events.ended, "eventos: começo da partida e tiro");
    updateGame(&jogo, atira, dt);
    confere(!jogo.events.phaseStarted && !jogo.events.shot, "eventos: valem para um quadro só");

    jogo.player.ammo = 0;
    updateGame(&jogo, semComandos(), dt);
    updateGame(&jogo, atira, dt);
    confere(jogo.events.emptyShot && !jogo.events.shot, "eventos: tiro sem munição");

    // Sem defesa, a vaca aparece e a partida acaba, cada coisa uma vez
    int vacas = 0, fins = 0;
    jogo = partidaNova();
    for (int quadro = 0; quadro < 40*60; ++quadro)
    {
        updateGame(&jogo, semComandos(), dt);
        vacas += jogo.events.cowAppeared;
        fins += jogo.events.ended;
    }
    confere(vacas >= 1 && fins == 1, "eventos: vaca e fim de jogo");
}

static void testaMira()
{
    Game jogo = partidaNova();
    jogo.player.direction = glm::vec4(0.0f, 0.0f, 2.0f, 0.0f); // o tamanho não importa
    confere(hitInSight(jogo).target == Target::Nothing, "mira: nada na frente");

    createAsteroid(&jogo.scene, jogo.player.geometry.position + glm::vec4(0.0f, 0.0f, 5.0f, 0.0f), jogo.asteroidBounds.max, jogo.asteroidBounds.min, 1.0f);
    confere(hitInSight(jogo).target == Target::Asteroid, "mira: asteroide");

    // A folga é um ângulo, então cresce com a distância
    const float borda = jogo.asteroidBounds.max.x;
    jogo.player.direction = glm::vec4(borda + 0.6f*5.0f*AIM_TOLERANCE, 0.0f, 5.0f, 0.0f);
    confere(hitInSight(jogo).target == Target::Asteroid, "mira: tem uma folga em volta do alvo");
    jogo.player.direction.x = borda + 1.6f*5.0f*AIM_TOLERANCE;
    confere(hitInSight(jogo).target == Target::Nothing, "mira: fora da folga, não acerta");

    jogo.player.direction = ORIGIN - jogo.player.geometry.position;
    confere(hitInSight(jogo).target == Target::Earth, "mira: Terra");

    // O acerto fica marcado, para a mira confirmar
    PlayerInput atira = semComandos();
    atira.shoot = true;
    confere(jogo.time - jogo.lastHitTime > 1.0f, "mira: sem acerto no começo");
    updateGame(&jogo, atira, 1.0f/60);
    confere(quaseIgual(jogo.lastHitTime, jogo.time), "mira: marca o acerto");
}

// A previsão tem de bater com o que acontece na partida
static float segundosAteFim(Game jogo)
{
    const float comeco = jogo.time;
    jogo.scene.earth.lives = 1;
    while (jogo.player.state && jogo.time < comeco + 60.0f)
    {
        jogo.lastAsteroidTime = jogo.lastCowTime = jogo.time; // não surge mais nada
        updateGame(&jogo, semComandos(), 1.0f/60);
    }
    return jogo.time - comeco;
}

static void testaAmeacas()
{
    Game jogo = partidaNova();
    confere(findThreats(jogo.scene).empty(), "ameaças: nenhuma no começo");

    createAsteroid(&jogo.scene, glm::vec4(3.0f, 6.0f, 15.0f, 1.0f), jogo.asteroidBounds.max, jogo.asteroidBounds.min, 1.5f);
    confere(quaseIgual(findThreats(jogo.scene)[0].seconds, segundosAteFim(jogo), 0.2f), "ameaças: prevê o impacto do asteroide");

    // O mais urgente vem primeiro, mesmo que não seja o mais perto
    createAsteroid(&jogo.scene, glm::vec4(0.0f, 0.0f, 12.0f, 1.0f), jogo.asteroidBounds.max, jogo.asteroidBounds.min, 0.5f);
    const std::vector<Threat> ameacas = findThreats(jogo.scene);
    confere(ameacas.size() == 2 && ameacas[0].position.x > 2.0f && ameacas[0].seconds < ameacas[1].seconds, "ameaças: em ordem de urgência");

    Game vaca = partidaNova();
    createCow(&vaca.scene, vaca.cowBounds.max, vaca.cowBounds.min, 5.0f);
    confere(quaseIgual(findThreats(vaca.scene)[0].seconds, segundosAteFim(vaca), 0.4f), "ameaças: prevê o impacto da vaca");
}

static void testaRecarga()
{
    Game jogo = partidaNova();
    jogo.player.ammo = 0;
    updateGame(&jogo, semComandos(), AMMO_RECHARGE - 0.1f);
    confere(jogo.player.ammo == 0 && rechargeProgress(jogo) > 0.9f && rechargeProgress(jogo) < 1.0f, "recarga: demora");
    updateGame(&jogo, semComandos(), 0.2f);
    confere(jogo.player.ammo == 1, "recarga: quem fica sem munição ganha um tiro");
    updateGame(&jogo, semComandos(), 2.0f*AMMO_RECHARGE);
    confere(jogo.player.ammo == 1, "recarga: só vale para quem está sem munição");
}

static void testaRecorde()
{
    const char* arquivo = "obj/recorde-teste.txt";
    confere(LoadRecord("obj/este-arquivo-nao-existe.txt") == 0, "recorde: sem arquivo, é zero");
    SaveRecord(arquivo, 1230);
    confere(LoadRecord(arquivo) == 1230, "recorde: lê o que guardou");
    std::remove(ProjectFile(arquivo).c_str());
}

static void testaAjustes()
{
    const char* arquivo = "obj/ajustes-teste.txt";
    const Settings padrao = LoadSettings("obj/este-arquivo-nao-existe.txt");
    confere(padrao.sensitivity == DEFAULT_SENSITIVITY && !padrao.muted, "ajustes: sem arquivo, valem os padrões");

    SaveSettings(arquivo, { 17, true });
    const Settings lidos = LoadSettings(arquivo);
    confere(lidos.sensitivity == 17 && lidos.muted, "ajustes: lê o que guardou");

    SaveSettings(arquivo, { 900, false });
    confere(LoadSettings(arquivo).sensitivity == MAX_SENSITIVITY, "ajustes: respeita os limites");
    std::remove(ProjectFile(arquivo).c_str());
}

void testaRegras()
{
    testaBezier();
    testaFimDeJogo();
    testaMovimento();
    testaTiro();
    testaTiroBarrado();
    testaVidasDaTerra();
    testaPartidaSemJogar();
    testaFases();
    testaPontuacao();
    testaExplosoes();
    testaEventos();
    testaMira();
    testaAmeacas();
    testaRecarga();
    testaRecorde();
    testaAjustes();
}
