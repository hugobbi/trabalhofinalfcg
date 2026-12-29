#pragma once

#include <string>

// Preferências do jogador, guardadas em um arquivo de texto. Os caminhos são a
// partir da pasta do projeto.

#define MIN_SENSITIVITY 1
#define MAX_SENSITIVITY 30
#define DEFAULT_SENSITIVITY 10

struct Settings
{
    int sensitivity; // do mouse, de MIN_SENSITIVITY a MAX_SENSITIVITY
    bool muted;
};

// Lê as preferências. O que faltar no arquivo, ou o arquivo inteiro, fica com o
// valor padrão.
Settings LoadSettings(const std::string& filename);

void SaveSettings(const std::string& filename, const Settings& settings);
