#pragma once

#include <string>

// Recorde de pontos, guardado em um arquivo de texto. Os caminhos são a partir
// da pasta do projeto.

// Lê o recorde. Sem arquivo ainda, o recorde é zero.
int LoadRecord(const std::string& filename);

void SaveRecord(const std::string& filename, int score);
