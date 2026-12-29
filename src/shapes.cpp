#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include "matrices.h"
#include "shaders.h"
#include "shapes.h"

// =========================
// Shaders das formas
// =========================

static const char* const g_vertex_source =
"#version 330 core\n"
"layout (location = 0) in vec2 position;\n"
"uniform mat4 transform;\n"
"void main()\n"
"{\n"
"    gl_Position = transform * vec4(position, 0.0, 1.0);\n"
"}\n";

static const char* const g_fragment_source =
"#version 330 core\n"
"uniform vec4 shape_color;\n"
"out vec4 color;\n"
"void main()\n"
"{\n"
"    color = shape_color;\n"
"}\n";

// =========================
// Preparação
// =========================

static GLuint g_program_id;
static GLint g_transform_uniform;
static GLint g_color_uniform;
static GLuint g_vertex_array_id;
static glm::mat4 g_window_to_ndc; // das unidades da janela para coordenadas de -1 a +1

void InitShapes()
{
    g_program_id = CreateGpuProgram(CompileShader(GL_VERTEX_SHADER, g_vertex_source, "shapes vertex shader"),
                                    CompileShader(GL_FRAGMENT_SHADER, g_fragment_source, "shapes fragment shader"));
    g_transform_uniform = glGetUniformLocation(g_program_id, "transform");
    g_color_uniform = glGetUniformLocation(g_program_id, "shape_color");

    // Os quatro primeiros vértices são o quadrado, e os três últimos, o triângulo
    const float vertices[] = {
        -1.0f,-1.0f,  +1.0f,-1.0f,  -1.0f,+1.0f,  +1.0f,+1.0f,
        -1.0f,-1.0f,  +1.0f, 0.0f,  -1.0f,+1.0f,
    };
    GLuint buffer_id;
    glGenVertexArrays(1, &g_vertex_array_id);
    glGenBuffers(1, &buffer_id);
    glBindVertexArray(g_vertex_array_id);
    glBindBuffer(GL_ARRAY_BUFFER, buffer_id);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void BeginShapes(float width, float height)
{
    g_window_to_ndc = Matrix_Scale(2.0f/width, 2.0f/height, 1.0f);
    glUseProgram(g_program_id);
    glBindVertexArray(g_vertex_array_id);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void EndShapes()
{
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glBindVertexArray(0);
    glUseProgram(0);
}

// =========================
// Formas
// =========================

static void Draw(const glm::mat4& transform, const Color& color, GLenum mode, GLint first, GLsizei count)
{
    glUniformMatrix4fv(g_transform_uniform, 1, GL_FALSE, glm::value_ptr(g_window_to_ndc * transform));
    glUniform4fv(g_color_uniform, 1, glm::value_ptr(color));
    glDrawArrays(mode, first, count);
}

void DrawSquare(const glm::mat4& transform, const Color& color)
{
    Draw(transform, color, GL_TRIANGLE_STRIP, 0, 4);
}

void DrawTriangle(const glm::mat4& transform, const Color& color)
{
    Draw(transform, color, GL_TRIANGLES, 4, 3);
}

void DrawRectangle(float x, float y, float width, float height, const Color& color)
{
    DrawSquare(Matrix_Translate(x, y, 0.0f) * Matrix_Scale(width/2, height/2, 1.0f), color);
}
