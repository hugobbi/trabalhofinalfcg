#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <glad/glad.h>
#include <stb_image.h>

#include "files.h"
#include "shaders.h"
#include "textrendering.h"
#include "utf8.h"

// =========================
// Medidas da fonte
// =========================

#define FONT_FILE "data/fonte/letras.png"
#define FONT_SIZE 14.0f // em escala 1, nas unidades da janela

// A imagem é uma grade de letras. Estas medidas vêm de data/fonte/gera_fonte.py
// e estão em relação ao tamanho da fonte.
#define ATLAS_COLUMNS 16
#define ATLAS_ROWS 12
#define ATLAS_FONT_SIZE 48.0f
#define CELL_WIDTH (40.0f/ATLAS_FONT_SIZE)
#define CELL_HEIGHT (72.0f/ATLAS_FONT_SIZE)
#define CELL_BASELINE (54.0f/ATLAS_FONT_SIZE) // do topo da célula
#define ADVANCE 0.6021f                       // de uma letra até a próxima
#define LINE_HEIGHT 1.164f

// =========================
// Shaders do texto
// =========================

static const char* const g_vertex_source =
"#version 330 core\n"
"layout (location = 0) in vec4 vertex;\n"
"out vec2 texcoords;\n"
"void main()\n"
"{\n"
"    gl_Position = vec4(vertex.xy, 0.0, 1.0);\n"
"    texcoords = vertex.zw;\n"
"}\n";

// A imagem guarda a distância até o contorno da letra, de 5 pixels por fora (0) a
// 5 por dentro (1). Convertida para pixels da tela, ela diz quanto de cada pixel
// a letra cobre, com um pouco a mais para os traços finos não ficarem apagados em
// telas comuns. Um contorno preto deixa o texto legível sobre as nuvens.
static const char* const g_fragment_source =
"#version 330 core\n"
"uniform sampler2D font;\n"
"in vec2 texcoords;\n"
"out vec4 color;\n"
"void main()\n"
"{\n"
"    float texels_por_pixel = fwidth(texcoords.y) * textureSize(font, 0).y;\n"
"    float distancia = (texture(font, texcoords).r - 0.5) * 10.0 / texels_por_pixel;\n"
"    float letra = clamp(distancia + 0.65, 0.0, 1.0);\n"
"    float contorno = clamp(distancia + 1.65, 0.0, 1.0);\n"
"    color = vec4(vec3(letra), max(letra, 0.7*contorno));\n"
"}\n";

// =========================
// Preparação
// =========================

static GLuint g_program_id;
static GLuint g_vertex_array_id;
static GLuint g_buffer_id;
static const GLuint g_texture_unit = 31; // longe das unidades das texturas da cena

static void LoadFont()
{
    int width, height, channels;
    stbi_set_flip_vertically_on_load(false);
    unsigned char* data = stbi_load(ProjectFile(FONT_FILE).c_str(), &width, &height, &channels, 1);
    if (data == NULL)
    {
        fprintf(stderr, "ERROR: Cannot open font file \"%s\".\n", FONT_FILE);
        std::exit(EXIT_FAILURE);
    }

    GLuint texture_id;
    glGenTextures(1, &texture_id);
    glActiveTexture(GL_TEXTURE0 + g_texture_unit);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);
}

void TextRendering_Init()
{
    LoadFont();
    g_program_id = CreateGpuProgram(CompileShader(GL_VERTEX_SHADER, g_vertex_source, "text vertex shader"),
                                    CompileShader(GL_FRAGMENT_SHADER, g_fragment_source, "text fragment shader"));
    glUseProgram(g_program_id);
    glUniform1i(glGetUniformLocation(g_program_id, "font"), g_texture_unit);
    glUseProgram(0);

    glGenVertexArrays(1, &g_vertex_array_id);
    glGenBuffers(1, &g_buffer_id);
    glBindVertexArray(g_vertex_array_id);
    glBindBuffer(GL_ARRAY_BUFFER, g_buffer_id);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// =========================
// Escrita
// =========================

// Lugar da letra na grade: ASCII, um quadrado para o que a fonte não tem e, por
// fim, as letras com acento
static int CellOf(uint32_t letter)
{
    if (letter >= 32 && letter < 127)
    {
        return letter - 32;
    }
    if (letter >= 160 && letter < 256)
    {
        return letter - 160 + 96;
    }
    return 95;
}

void TextRendering_PrintString(GLFWwindow* window, const std::string& str, float x, float y, float scale)
{
    // Tamanho da fonte na tela, que vai de -1 a +1 em cada eixo
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    const float size_x = 2.0f * FONT_SIZE * scale / width;
    const float size_y = 2.0f * FONT_SIZE * scale / height;

    // Junta os retângulos de todas as letras para desenhar a frase de uma vez.
    // Uma chamada por letra é um padrão lento, sobretudo no macOS.
    struct Vertex
    {
        float x, y, s, t;
    };
    std::vector<Vertex> vertices;
    for (uint32_t letter : DecodeUtf8(str))
    {
        const int cell = CellOf(letter);
        const float left = x - 0.5f*(CELL_WIDTH - ADVANCE)*size_x;
        const float right = left + CELL_WIDTH*size_x;
        const float top = y + CELL_BASELINE*size_y;
        const float bottom = top - CELL_HEIGHT*size_y;
        const float s0 = (float)(cell % ATLAS_COLUMNS) / ATLAS_COLUMNS;
        const float t0 = (float)(cell / ATLAS_COLUMNS) / ATLAS_ROWS;
        const float s1 = s0 + 1.0f/ATLAS_COLUMNS;
        const float t1 = t0 + 1.0f/ATLAS_ROWS;

        const Vertex quad[] = {
            { left, top, s0, t0 }, { left, bottom, s0, t1 }, { right, bottom, s1, t1 },
            { left, top, s0, t0 }, { right, bottom, s1, t1 }, { right, top, s1, t0 },
        };
        vertices.insert(vertices.end(), quad, quad + 6);
        x += ADVANCE*size_x;
    }

    glUseProgram(g_program_id);
    glBindVertexArray(g_vertex_array_id);
    glBindBuffer(GL_ARRAY_BUFFER, g_buffer_id);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDrawArrays(GL_TRIANGLES, 0, vertices.size());
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);
}

float TextRendering_Width(GLFWwindow* window, const std::string& str, float scale)
{
    return DecodeUtf8(str).size() * TextRendering_CharWidth(window) * scale;
}

float TextRendering_LineHeight(GLFWwindow* window)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    return 2.0f * LINE_HEIGHT * FONT_SIZE / height;
}

float TextRendering_CharWidth(GLFWwindow* window)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    return 2.0f * ADVANCE * FONT_SIZE / width;
}
