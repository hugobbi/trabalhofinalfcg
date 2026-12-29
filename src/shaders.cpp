#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

#include "files.h"
#include "shaders.h"

// =========================
// Compilação e linkagem
// =========================

// Mostra no terminal o que o driver da placa de vídeo disse sobre um shader ou
// programa. Sem erros nem avisos, a mensagem vem vazia.
static void PrintLog(const std::string& title, const std::vector<GLchar>& log)
{
    if (log.size() > 1)
    {
        fprintf(stderr, "%s\n%s\n", title.c_str(), log.data());
    }
}

GLuint CompileShader(GLenum type, const std::string& source, const std::string& name)
{
    GLuint shader_id = glCreateShader(type);
    const GLchar* text = source.c_str();
    glShaderSource(shader_id, 1, &text, NULL);
    glCompileShader(shader_id);

    GLint compiled_ok = GL_FALSE;
    GLint log_length = 0;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &compiled_ok);
    glGetShaderiv(shader_id, GL_INFO_LOG_LENGTH, &log_length);

    std::vector<GLchar> log(log_length);
    glGetShaderInfoLog(shader_id, log_length, NULL, log.data());
    PrintLog((compiled_ok ? "WARNING: OpenGL compilation of " : "ERROR: OpenGL compilation failed: ") + name, log);

    return shader_id;
}

GLuint CreateGpuProgram(GLuint vertex_shader_id, GLuint fragment_shader_id)
{
    GLuint program_id = glCreateProgram();
    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);
    glLinkProgram(program_id);

    GLint linked_ok = GL_FALSE;
    glGetProgramiv(program_id, GL_LINK_STATUS, &linked_ok);
    if (linked_ok == GL_FALSE)
    {
        GLint log_length = 0;
        glGetProgramiv(program_id, GL_INFO_LOG_LENGTH, &log_length);
        std::vector<GLchar> log(log_length);
        glGetProgramInfoLog(program_id, log_length, NULL, log.data());
        PrintLog("ERROR: OpenGL linking of program failed.", log);
        glDeleteProgram(program_id);
        program_id = 0;
    }

    // Depois da linkagem, o programa já tem a sua cópia dos shaders
    glDeleteShader(vertex_shader_id);
    glDeleteShader(fragment_shader_id);

    return program_id;
}

// =========================
// Leitura dos arquivos
// =========================

static std::string ReadTextFile(const char* filename)
{
    std::ifstream file(ProjectFile(filename).c_str());
    if (!file)
    {
        fprintf(stderr, "ERROR: Cannot open file \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }

    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

GLuint LoadGpuProgram(const char* vertex_filename, const char* fragment_filename)
{
    GLuint vertex_shader_id = CompileShader(GL_VERTEX_SHADER, ReadTextFile(vertex_filename), vertex_filename);
    GLuint fragment_shader_id = CompileShader(GL_FRAGMENT_SHADER, ReadTextFile(fragment_filename), fragment_filename);
    return CreateGpuProgram(vertex_shader_id, fragment_shader_id);
}
