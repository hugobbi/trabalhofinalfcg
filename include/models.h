#pragma once

#include <vector>

#include <tiny_obj_loader.h>

#include "game.h"

// Modelos geométricos na memória do programa. Nada aqui depende de OpenGL: quem
// envia os modelos para a placa de vídeo é meshes.cpp.

// Modelo lido de um arquivo ".obj" ou gerado por código.
// Veja https://en.wikipedia.org/wiki/Wavefront_.obj_file
struct ObjModel
{
    tinyobj::attrib_t                attrib;
    std::vector<tinyobj::shape_t>    shapes;
    std::vector<tinyobj::material_t> materials;
};

// Lê um arquivo ".obj", com o caminho a partir da pasta do projeto. Encerra o
// programa se não conseguir.
ObjModel LoadObjModel(const char* filename);

// Gera uma esfera de raio 1 centrada na origem, dividida em meridianos (fatias
// em volta do eixo Y) e paralelos (faixas do polo sul ao polo norte)
ObjModel CreateSphere(int meridians, int parallels);

// Gera um quadrado no plano XY, de -1 a +1 em cada eixo
ObjModel CreateSquare();

// Calcula as normais dos vértices de um modelo cujo arquivo não as traz
void ComputeNormals(ObjModel* model);

// Mede a caixa alinhada aos eixos que envolve o modelo
ModelBounds ComputeBounds(const ObjModel& model);
