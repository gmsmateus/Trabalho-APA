// vc.h
#pragma once
#include <vector>
#include "tipos.h"
#include "sat.h"

using Cobertura = std::vector<int>;   // lista de vértices

// Redução 3-SAT -> Vertex Cover: devolve (nv, arestas, k) com k = n + 2m.
InstanciaVC reduzir(const Instancia3SAT& f);

// Verificador polinomial: |C| <= k e toda aresta tem uma extremidade em C.
bool verificar(const InstanciaVC& I, const Cobertura& C);

// Ida: atribuição que satisfaz a fórmula -> cobertura válida de I.
Cobertura ida(int n, const std::vector<Clausula>& clausulas,
              const InstanciaVC& I, const Atribuicao& a);

// Volta: cobertura válida de I -> atribuição que satisfaz a fórmula.
Atribuicao volta(int n, const std::vector<Clausula>& clausulas,
                 const InstanciaVC& I, const Cobertura& C);

// Solver exato de Vertex Cover (branch and bound).
// Se existir cobertura com no máximo I.k vértices, devolve true e preenche 'C'.
bool resolverVC(const InstanciaVC& I, Cobertura& C);