// Testes das partes que não dependem de janela nem de OpenGL

#include <cmath>
#include <cstdio>

#include "confere.h"

static int g_total = 0;
static int g_falhas = 0;

void confere(bool condicao, const char* descricao)
{
    g_total++;
    if (!condicao)
    {
        g_falhas++;
        printf("FALHOU: %s\n", descricao);
    }
}

bool quaseIgual(float a, float b, float folga)
{
    return std::fabs(a - b) <= folga;
}

int main()
{
    testaMatrizes();
    testaColisoes();
    testaModelos();
    testaRegras();
    testaTexto();

    printf("%d de %d testes passaram\n", g_total - g_falhas, g_total);
    return g_falhas == 0 ? 0 : 1;
}
