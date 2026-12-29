#pragma once

#include <string>

#include <glad/glad.h>

// Leitura, compilação e linkagem dos programas que rodam na placa de vídeo (GPU).

// Compila um shader. "name" só aparece nas mensagens de erro.
GLuint CompileShader(GLenum type, const std::string& source, const std::string& name);

// Junta um Vertex Shader e um Fragment Shader em um programa de GPU. Devolve
// zero se eles tiverem algum erro.
GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id);

// Faz tudo a partir de dois arquivos GLSL, com os caminhos a partir da pasta do
// projeto. Também devolve zero em caso de erro.
GLuint LoadGpuProgram(const char* vertex_filename, const char* fragment_filename);
