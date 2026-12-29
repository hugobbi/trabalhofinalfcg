#pragma once

#include "game.h"

// Música e efeitos. Se não houver dispositivo de som, ou se faltar um arquivo,
// o jogo segue mudo.

// Carrega os sons e começa a música. Chame uma vez.
void OpenSound();
void CloseSound();

// Toca o que corresponde ao que acabou de acontecer na partida
void PlayGameSounds(const Game& game);

void SetMuted(bool muted);
