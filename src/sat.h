// sat.h
#pragma once
#include <string>
#include <vector>
#include "tipos.h"

// Atribuição: vetor de tamanho n+1, usando as posições 1..n (a[i] = valor de xi).
using Atribuicao = std::vector<bool>;

// Lê uma instância de 3-SAT de um arquivo.
Instancia3SAT carregarInstancia(const std::string& arquivo);

// Avaliador independente: true se a atribuição torna TODAS as cláusulas verdadeiras.
// Não usa nada da redução, é o que valida a função volta.
bool avaliar(const Instancia3SAT& f, const Atribuicao& a);

// Gera uma fórmula 3-CNF aleatória (3 variáveis distintas por cláusula).
Instancia3SAT gerarAleatoria(int n, int m, unsigned semente);

// Solver de SAT (backtracking). Se for satisfatível, devolve true e preenche 'a'.
bool resolverSAT(const Instancia3SAT& f, Atribuicao& a);

// Grava a fórmula em DIMACS. O comentário (opcional) vira uma linha "c ...".
void salvarInstancia(const Instancia3SAT& f, const std::string& arquivo,
                     const std::string& comentario = "");