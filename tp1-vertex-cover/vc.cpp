#include "../src/vc.h"
#include <stdexcept>

namespace {

int verticeLiteral(int lit) {
    if (lit == 0) {
        throw std::invalid_argument("Literal nao pode ser zero");
    }
    if (lit > 0) {
        return 2 * (lit - 1);
    }
    return 2 * (-lit - 1) + 1;
}

} // namespace

InstanciaVC reduzir(const Instancia3SAT& f) {
    int n = f.n;
    int m = static_cast<int>(f.clausulas.size());

    InstanciaVC inst;
    inst.nv = 2 * n + 3 * m;
    inst.k = n + 2 * m;
    inst.arestas.reserve(n + 3 * m + 3 * m);

    // 1. Gadgets das variaveis: (2*i, 2*i + 1)
    for (int i = 0; i < n; ++i) {
        inst.arestas.emplace_back(2 * i, 2 * i + 1);
    }

    // 2. Gadgets das clausulas (triangulos) e ligacoes com literais
    int baseClausulas = 2 * n;
    for (int j = 0; j < m; ++j) {
        int v0 = baseClausulas + 3 * j;
        int v1 = v0 + 1;
        int v2 = v0 + 2;

        inst.arestas.emplace_back(v0, v1);
        inst.arestas.emplace_back(v1, v2);
        inst.arestas.emplace_back(v0, v2);

        int verts[3] = {v0, v1, v2};
        for (int p = 0; p < 3; ++p) {
            int uLit = verticeLiteral(f.clausulas[j][p]);
            inst.arestas.emplace_back(verts[p], uLit);
        }
    }

    return inst;
}