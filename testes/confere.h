#pragma once

// Ferramentas dos testes. Rode tudo com: make teste

// Conta um teste e, se a condição for falsa, mostra a descrição dele
void confere(bool condicao, const char* descricao);

// Compara números com folga para o arredondamento
bool quaseIgual(float a, float b, float folga = 1e-5f);

// Cada arquivo testa um assunto
void testaMatrizes();
void testaColisoes();
void testaModelos();
void testaRegras();
void testaTexto();
