#include <cstdio>
#include <fstream>

#include "files.h"
#include "record.h"

int LoadRecord(const std::string& filename)
{
    std::ifstream file(ProjectFile(filename).c_str());
    int score = 0;
    file >> score;
    return file ? score : 0;
}

void SaveRecord(const std::string& filename, int score)
{
    std::ofstream file(ProjectFile(filename).c_str());
    file << score << "\n";
    if (!file)
    {
        fprintf(stderr, "WARNING: Cannot save the record in \"%s\".\n", filename.c_str());
    }
}
