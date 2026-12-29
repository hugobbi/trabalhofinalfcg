#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "files.h"

// Descobre a pasta do projeto a partir de onde está o executável, que fica
// sempre em bin/<sistema>/ ou obj/<sistema>/
static std::string FindProjectFolder()
{
    // No Linux, este nome sempre leva ao executável em uso. O macOS tem uma
    // função para isso.
    char program[PATH_MAX] = "/proc/self/exe";
#ifdef __APPLE__
    uint32_t size = sizeof(program);
    _NSGetExecutablePath(program, &size);
#endif

    char path[PATH_MAX];
    if (realpath(program, path) == NULL)
    {
        fprintf(stderr, "ERROR: Cannot find the folder of the program.\n");
        std::exit(EXIT_FAILURE);
    }

    // Tira o nome do executável e duas pastas
    std::string folder = path;
    for (int i = 0; i < 3; ++i)
    {
        folder.erase(folder.rfind('/'));
    }
    return folder;
}

std::string ProjectFile(const std::string& path)
{
    static const std::string project_folder = FindProjectFolder();
    return project_folder + "/" + path;
}
