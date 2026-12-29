#pragma once

#include <glad/glad.h>

#include "models.h"

// Modelos na memória da placa de vídeo (GPU), prontos para desenhar.

struct Mesh
{
    GLuint vertex_array_object_id; // VAO onde estão os atributos do modelo
    GLsizei num_indices;
    ModelBounds bounds;            // caixa que envolve o modelo
};

// Envia um modelo para a GPU
Mesh UploadMesh(const ObjModel& model);

// Desenha o modelo com o programa de GPU em uso
void DrawMesh(const Mesh& mesh);
