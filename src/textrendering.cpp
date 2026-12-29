// Based on http://hamelot.io/visualization/opengl-text-without-any-external-libraries/
//   and on https://github.com/rougier/freetype-gl
#include <string>
#include <vector>

#include <glad/glad.h>

#include "dejavufont.h"
#include "shaders.h"
#include "textrendering.h"
#include "utils.h"

// =========================
// Shaders do texto
// =========================

static const char* const textvertexshader_source = ""
"#version 330\n"
"layout (location = 0) in vec4 position;\n"
"uniform vec2 offset;\n"
"out vec2 texCoords;\n"
"void main()\n"
"{\n"
    "gl_Position = vec4(position.xy + offset, 0, 1);\n"
    "texCoords = position.zw;\n"
"}\n"
"\0";

static const char* const textfragmentshader_source = ""
"#version 330\n"
"uniform sampler2D tex;\n"
"uniform vec3 color;\n"
"in vec2 texCoords;\n"
"out vec4 fragColor;\n"
"void main()\n"
"{\n"
    "fragColor = vec4(color, texture(tex, texCoords).r);\n"
"}\n"
"\0";

// =========================
// Preparação
// =========================

static GLuint textVAO;
static GLuint textVBO;
static GLuint textprogram_id;
static GLuint texttexture_id;
static GLint textoffset_uniform;
static GLint textcolor_uniform;

void TextRendering_Init()
{
    GLuint sampler;

    glGenBuffers(1, &textVBO);
    glGenVertexArrays(1, &textVAO);
    glGenTextures(1, &texttexture_id);
    glGenSamplers(1, &sampler);
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glCheckError();

    GLuint textvertexshader_id = CompileShader(GL_VERTEX_SHADER, textvertexshader_source, "text vertex shader");
    GLuint textfragmentshader_id = CompileShader(GL_FRAGMENT_SHADER, textfragmentshader_source, "text fragment shader");
    textprogram_id = CreateGpuProgram(textvertexshader_id, textfragmentshader_id);
    glCheckError();

    GLuint texttex_uniform;
    texttex_uniform = glGetUniformLocation(textprogram_id, "tex");
    textoffset_uniform = glGetUniformLocation(textprogram_id, "offset");
    textcolor_uniform = glGetUniformLocation(textprogram_id, "color");
    glCheckError();

    GLuint textureunit = 31;
    glActiveTexture(GL_TEXTURE0 + textureunit);
    glBindTexture(GL_TEXTURE_2D, texttexture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, dejavufont.tex_width, dejavufont.tex_height, 0, GL_RED, GL_UNSIGNED_BYTE, dejavufont.tex_data);
    glBindSampler(textureunit, sampler);
    glCheckError();

    glBindVertexArray(textVAO);

    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glCheckError();

    glUseProgram(textprogram_id);
    glUniform1i(texttex_uniform, textureunit);
    glUseProgram(0);
    glCheckError();

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glCheckError();
}

// =========================
// Escrita
// =========================

static const float textscale = 1.5f;

void TextRendering_PrintString(GLFWwindow* window, const std::string &str, float x, float y, float scale)
{
    scale *= textscale;
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    float sx = scale / width;
    float sy = scale / height;

    // Junta os retângulos de todas as letras para desenhar a frase de uma vez.
    // Uma chamada por letra é um padrão lento, sobretudo no macOS.
    struct Vertex {float x, y, s, t;};
    std::vector<Vertex> vertices;
    vertices.reserve(6 * str.size());

    for (size_t i = 0; i < str.size(); i++)
    {
        // Find the glyph for the character we are looking for
        texture_glyph_t *glyph = 0;
        for (size_t j = 0; j < dejavufont.glyphs_count; ++j)
        {
            if (dejavufont.glyphs[j].codepoint == (uint32_t)str[i])
            {
                glyph = &dejavufont.glyphs[j];
                break;
            }
        }
        if (!glyph)
        {
            continue;
        }
        x += glyph->kerning[0].kerning;
        float x0 = (float) (x + glyph->offset_x * sx);
        float y0 = (float) (y + glyph->offset_y * sy);
        float x1 = (float) (x0 + glyph->width * sx);
        float y1 = (float) (y0 - glyph->height * sy);

        float s0 = glyph->s0 - 0.5f/dejavufont.tex_width;
        float t0 = glyph->t0 - 0.5f/dejavufont.tex_height;
        float s1 = glyph->s1 - 0.5f/dejavufont.tex_width;
        float t1 = glyph->t1 - 0.5f/dejavufont.tex_height;

        const Vertex data[6] = {
            { x0, y0, s0, t0 },
            { x0, y1, s0, t1 },
            { x1, y1, s1, t1 },
            { x0, y0, s0, t0 },
            { x1, y1, s1, t1 },
            { x1, y0, s1, t0 }
        };

        vertices.insert(vertices.end(), data, data + 6);

        x += (glyph->advance_x * sx);
    }

    if (vertices.empty())
    {
        return;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDepthFunc(GL_ALWAYS);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glUseProgram(textprogram_id);
    glBindVertexArray(textVAO);

    // Sombra preta, para o texto continuar legível sobre as nuvens da Terra
    glUniform2f(textoffset_uniform, sx, -sy);
    glUniform3f(textcolor_uniform, 0.0f, 0.0f, 0.0f);
    glDrawArrays(GL_TRIANGLES, 0, vertices.size());

    glUniform2f(textoffset_uniform, 0.0f, 0.0f);
    glUniform3f(textcolor_uniform, 1.0f, 1.0f, 1.0f);
    glDrawArrays(GL_TRIANGLES, 0, vertices.size());

    glBindVertexArray(0);
    glUseProgram(0);
    glDepthFunc(GL_LESS);

    glDisable(GL_BLEND);
}

float TextRendering_LineHeight(GLFWwindow* window)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    return dejavufont.height / height * textscale;
}

float TextRendering_CharWidth(GLFWwindow* window)
{
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    return dejavufont.glyphs[32].advance_x / width * textscale;
}
