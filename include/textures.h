#pragma once

#include <glad/glad.h>

// Lê uma imagem e a deixa pronta na unidade de textura dada da placa de vídeo.
// O caminho é a partir da pasta do projeto. Encerra o programa se não conseguir
// ler o arquivo.
void LoadTextureImage(const char* filename, GLuint textureunit);
