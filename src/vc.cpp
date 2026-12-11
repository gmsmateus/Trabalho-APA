// vc.cpp
#include "vc.h"
#include <cstdlib>

// vértice de variável do literal l (l > 0: xi, l < 0: não xi)
static int vertVar(int l) {
    return l > 0 ? 2 * (l - 1) : 2 * (-l - 1) + 1;
}

// ---------- redução 3-SAT -> Vertex Cover ----------
InstanciaVC reduzir(const Instancia3SAT& f) {
    int n = f.n;
    int m = (int)f.clausulas.size();

    InstanciaVC I;
    I.nv = 2 * n + 3 * m;
    I.k  = n + 2 * m;

    // (E1) uma aresta por variável: xi -- não xi
    for (int i = 0; i < n; i++)
        I.arestas.push_back({2 * i, 2 * i + 1});

    for (int j = 0; j < m; j++) {
        int base = 2 * n + 3 * j;
        // (E3) ligação: vértice do triângulo -- vértice de variável do mesmo literal
        for (int p = 0; p < 3; p++)
            I.arestas.push_back({base + p, vertVar(f.clausulas[j][p])});
        // (E2) triângulo
        I.arestas.push_back({base,     base + 1});
        I.arestas.push_back({base + 1, base + 2});
        I.arestas.push_back({base,     base + 2});
    }
    return I;
}

// ---------- verificador polinomial ----------
bool verificar(const InstanciaVC& I, const Cobertura& C) {
    std::vector<char> emC(I.nv, 0);
    int distintos = 0;
    for (int v : C) {
        if (v < 0 || v >= I.nv) return false;     // vértice inexistente
        if (!emC[v]) { emC[v] = 1; distintos++; } // conta só vértices distintos
    }
    if (distintos > I.k) return false;
    for (auto [u, v] : I.arestas)
        if (!emC[u] && !emC[v]) return false;     // aresta descoberta
    return true;
}

// ---------- ida: atribuição que satisfaz -> cobertura ----------
Cobertura ida(int n, const std::vector<Clausula>& clausulas,
              const InstanciaVC& I, const Atribuicao& a) {
    (void)I;
    Cobertura C;

    // passo 1: o vértice do literal verdadeiro de cada variável
    for (int i = 1; i <= n; i++)
        C.push_back(a[i] ? 2 * (i - 1) : 2 * (i - 1) + 1);

    // passo 2: em cada triângulo, o primeiro literal verdadeiro fica de fora
    for (int j = 0; j < (int)clausulas.size(); j++) {
        int fora = -1;
        for (int p = 0; p < 3 && fora < 0; p++) {
            int l = clausulas[j][p];
            if ((l > 0) == a[std::abs(l)]) fora = p;
        }
        // se a não satisfaz a cláusula, fora = -1 e entram os 3 (o verificar rejeita)
        for (int p = 0; p < 3; p++)
            if (p != fora) C.push_back(2 * n + 3 * j + p);
    }
    return C;
}

// ---------- volta: cobertura válida -> atribuição ----------
Atribuicao volta(int n, const std::vector<Clausula>& clausulas,
                 const InstanciaVC& I, const Cobertura& C) {
    (void)clausulas;
    std::vector<char> emC(I.nv, 0);
    for (int v : C) {
        if (v >= 0 && v < I.nv) {
            emC[v] = 1;
        }
    }

    Atribuicao a(n + 1, false);
    for (int i = 1; i <= n; i++) {
        int vPos = 2 * (i - 1);
        if (vPos < I.nv) {
            a[i] = (emC[vPos] != 0);
        }
    }
    return a;
}

// ---------- solver exato de Vertex Cover (branch and bound) ----------
static bool buscarVC(const InstanciaVC& I, std::vector<char>& emC,
                     Cobertura& C, int orcamento) {
    int nv = I.nv;

    // grau de cada vértice considerando só as arestas ainda descobertas
    std::vector<int> grau(nv, 0);
    bool temAresta = false;
    for (auto [u, w] : I.arestas)
        if (!emC[u] && !emC[w]) { grau[u]++; grau[w]++; temAresta = true; }

    if (!temAresta) return true;       // tudo coberto
    if (orcamento == 0) return false;  // sobrou aresta e acabou o orçamento

    // poda: um emparelhamento guloso é limite inferior da cobertura restante
    std::vector<char> usado(nv, 0);
    int emparelhadas = 0;
    for (auto [u, w] : I.arestas)
        if (!emC[u] && !emC[w] && !usado[u] && !usado[w]) {
            usado[u] = usado[w] = 1;
            emparelhadas++;
        }
    if (emparelhadas > orcamento) return false;

    // regra de grau 1: o vizinho do vértice pendente pode entrar sem perder otimalidade
    for (auto [u, w] : I.arestas) {
        if (emC[u] || emC[w]) continue;
        int forcado = -1;
        if (grau[u] == 1) forcado = w;
        else if (grau[w] == 1) forcado = u;
        if (forcado >= 0) {
            emC[forcado] = 1; C.push_back(forcado);
            if (buscarVC(I, emC, C, orcamento - 1)) return true;
            C.pop_back(); emC[forcado] = 0;
            return false;
        }
    }

    // ramificação no vértice de maior grau: ou ele entra, ou todos os vizinhos entram
    int v = 0;
    for (int i = 1; i < nv; i++)
        if (grau[i] > grau[v]) v = i;

    // ramo A: v entra na cobertura
    emC[v] = 1; C.push_back(v);
    if (buscarVC(I, emC, C, orcamento - 1)) return true;
    C.pop_back(); emC[v] = 0;

    // ramo B: v fica de fora, então todos os vizinhos descobertos entram
    std::vector<int> viz;
    std::vector<char> visto(nv, 0);
    for (auto [x, y] : I.arestas) {
        if (emC[x] || emC[y]) continue;
        int o = (x == v) ? y : (y == v ? x : -1);
        if (o >= 0 && !visto[o]) { visto[o] = 1; viz.push_back(o); }
    }
    if ((int)viz.size() > orcamento) return false;
    for (int o : viz) { emC[o] = 1; C.push_back(o); }
    if (buscarVC(I, emC, C, orcamento - (int)viz.size())) return true;
    for (int o : viz) { emC[o] = 0; C.pop_back(); }
    return false;
}

bool resolverVC(const InstanciaVC& I, Cobertura& C) {
    std::vector<char> emC(I.nv, 0);
    C.clear();
    return buscarVC(I, emC, C, I.k);
}