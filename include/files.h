#pragma once

#include <string>

// Caminho completo de um arquivo do projeto, dado a partir da pasta do projeto:
// ProjectFile("data/cow/aguaviva.jpg"). Assim o jogo pode ser aberto de
// qualquer pasta.
std::string ProjectFile(const std::string& path);
