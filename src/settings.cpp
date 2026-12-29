#include <algorithm>
#include <cstdio>
#include <fstream>

#include "files.h"
#include "settings.h"

// Cada linha do arquivo tem um nome e um número
Settings LoadSettings(const std::string& filename)
{
    Settings settings = { DEFAULT_SENSITIVITY, false };
    std::ifstream file(ProjectFile(filename).c_str());
    std::string name;
    int value;
    while (file >> name >> value)
    {
        if (name == "sensibilidade")
        {
            settings.sensitivity = std::max(MIN_SENSITIVITY, std::min(value, MAX_SENSITIVITY));
        }
        else if (name == "mudo")
        {
            settings.muted = value != 0;
        }
    }
    return settings;
}

void SaveSettings(const std::string& filename, const Settings& settings)
{
    std::ofstream file(ProjectFile(filename).c_str());
    file << "sensibilidade " << settings.sensitivity << "\n"
         << "mudo " << settings.muted << "\n";
    if (!file)
    {
        fprintf(stderr, "WARNING: Cannot save the settings in \"%s\".\n", filename.c_str());
    }
}
