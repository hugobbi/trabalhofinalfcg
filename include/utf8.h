#pragma once

#include <cstdint>
#include <string>
#include <vector>

// O código-fonte guarda os textos em UTF-8, em que uma letra com acento ocupa
// mais de um byte. Separa um texto nos códigos das suas letras. No lugar de cada
// byte que não forma uma letra, devolve INVALID_LETTER.
#define INVALID_LETTER 0xFFFD
std::vector<uint32_t> DecodeUtf8(const std::string& text);
