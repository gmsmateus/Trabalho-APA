#pragma once
#include <array>
#include <vector>
#include <utility>

using Clausula = std::array<int,3>;
struct Instancia3SAT { int n; std::vector<Clausula> clausulas; };
struct InstanciaVC   { int nv; std::vector<std::pair<int,int>> arestas; int k; };