#include "../src/vc.h"
#include <stdexcept>
#include <vector>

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

bool literalVerdadeiro(int lit, const Atribuicao& a) {
    int var = (lit > 0) ? lit : -lit;
    if (var < 1 || var >= static_cast<int>(a.size())) {
        return false;
    }
    bool valVar = a[var];
    return (lit > 0) ? valVar : !valVar;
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

Cobertura ida(int n, const std::vector<Clausula>& clausulas,
              const InstanciaVC& I, const Atribuicao& a) {
    (void)I;
    int m = static_cast<int>(clausulas.size());
    Cobertura cobertura;
    cobertura.reserve(n + 2 * m);

    // 1. Escolhe 1 vertice por gadget de variavel (n vertices)
    for (int i = 0; i < n; ++i) {
        bool val = (i + 1 < static_cast<int>(a.size())) ? a[i + 1] : false;
        int vPos = 2 * i;
        int vNeg = 2 * i + 1;
        cobertura.push_back(val ? vPos : vNeg);
    }

    // 2. Para cada clausula, deixa 1 literal verdadeiro fora e pega os outros 2 (2*m vertices)
    int baseClausulas = 2 * n;
    for (int j = 0; j < m; ++j) {
        int livre = 0;
        for (int p = 0; p < 3; ++p) {
            if (literalVerdadeiro(clausulas[j][p], a)) {
                livre = p;
                break;
            }
        }

        int base = baseClausulas + 3 * j;
        for (int p = 0; p < 3; ++p) {
            if (p != livre) {
                cobertura.push_back(base + p);
            }
        }
    }

    return cobertura;
}

Atribuicao volta(int n, const std::vector<Clausula>& clausulas,
                   const InstanciaVC& I, const Cobertura& C) {
    (void)clausulas;
    int totalVertices = (I.nv > 0) ? I.nv : (2 * n);
    std::vector<bool> naCobertura(totalVertices, false);

    for (int v : C) {
        if (v >= 0 && v < totalVertices) {
            naCobertura[v] = true;
        }
    }

    Atribuicao a(n + 1, false);
    for (int i = 0; i < n; ++i) {
        int vPos = 2 * i;
        if (vPos < totalVertices && naCobertura[vPos]) {
            a[i + 1] = true;
        }
    }

    return a;
}