// Testes da leitura de textos em UTF-8

#include <string>
#include <vector>

#include "confere.h"
#include "utf8.h"

typedef std::vector<uint32_t> Letras;

void testaTexto()
{
    confere(DecodeUtf8("").empty(), "utf-8: texto vazio");
    confere(DecodeUtf8("Sim") == Letras({ 'S', 'i', 'm' }), "utf-8: letras sem acento");
    confere(DecodeUtf8("Munição") == Letras({ 'M', 'u', 'n', 'i', 0xE7, 0xE3, 'o' }), "utf-8: letras com acento");
    confere(DecodeUtf8("€😀") == Letras({ 0x20AC, 0x1F600 }), "utf-8: letras de 3 e 4 bytes");

    // Um texto estragado não derruba o jogo nem estraga o resto da frase
    confere(DecodeUtf8("a\xC3") == Letras({ 'a', INVALID_LETTER }), "utf-8: letra cortada no fim");
    confere(DecodeUtf8("\xE7" "a") == Letras({ INVALID_LETTER, 'a' }), "utf-8: letra em outra codificação");
}
