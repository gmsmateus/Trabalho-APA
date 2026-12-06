// sat.cpp
#include "sat.h"
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>

// ---------- leitura (DIMACS) ----------
Instancia3SAT carregarInstancia(const std::string& arquivo) {
    std::ifstream in(arquivo);
    if (!in) throw std::runtime_error("nao foi possivel abrir " + arquivo);

    Instancia3SAT f;
    int m = 0;
    bool achouCabecalho = false;
    std::string linha;

    while (std::getline(in, linha)) {
        if (linha.empty() || linha[0] == 'c') continue;
        if (linha[0] == 'p') {
            std::istringstream ss(linha);
            std::string p, cnf;
            ss >> p >> cnf >> f.n >> m;
            if (!ss || cnf != "cnf") throw std::runtime_error("cabecalho invalido");
            achouCabecalho = true;
            break;
        }
    }
    if (!achouCabecalho) throw std::runtime_error("cabecalho 'p cnf' nao encontrado");

    f.clausulas.resize(m);
    for (auto& c : f.clausulas) {
        int fim;
        in >> c[0] >> c[1] >> c[2] >> fim;
        if (!in || fim != 0)
            throw std::runtime_error("clausula mal formatada (esperado 3 literais e 0)");
        for (int l : c)
            if (l == 0 || std::abs(l) > f.n)
                throw std::runtime_error("literal fora do intervalo");
    }
    return f;
}

bool avaliar(const Instancia3SAT& f, const Atribuicao& a) {
    for (const auto& c : f.clausulas) {
        bool satisfeita = false;
        for (int l : c) {
            bool valor = a[std::abs(l)] ? (l > 0) : (l < 0);
            if (valor) satisfeita = true;
        }
        if (!satisfeita) return false;
    }
    return true;
}

// ---------- gerador aleatório ----------
Instancia3SAT gerarAleatoria(int n, int m, unsigned semente) {
    if (n < 3) throw std::invalid_argument("precisa de n >= 3 (3 variaveis distintas)");
    std::mt19937 rng(semente);
    std::uniform_int_distribution<int> varDist(1, n);
    std::bernoulli_distribution sinal(0.5);

    Instancia3SAT f;
    f.n = n;
    f.clausulas.resize(m);
    for (auto& c : f.clausulas) {
        int v[3];
        do {
            for (int p = 0; p < 3; p++) v[p] = varDist(rng);
        } while (v[0] == v[1] || v[0] == v[2] || v[1] == v[2]);
        for (int p = 0; p < 3; p++)
            c[p] = sinal(rng) ? v[p] : -v[p];
    }
    return f;
}

// ---------- solver de SAT (backtracking com poda) ----------

static bool clausulaFalsa(const Clausula& c, const std::vector<int>& val) {
    for (int l : c) {
        int x = val[std::abs(l)];
        if (x == -1) return false;            
        if ((x == 1) == (l > 0)) return false; 
    }
    return true;
}

static bool buscar(const Instancia3SAT& f, std::vector<int>& val, int i) {
    if (i > f.n) return true;
    for (int v = 1; v >= 0; v--) {
        val[i] = v;
        bool ok = true;
        for (const auto& c : f.clausulas)
            if (clausulaFalsa(c, val)) { ok = false; break; }
        if (ok && buscar(f, val, i + 1)) return true;
    }
    val[i] = -1;       
    return false;
}

bool resolverSAT(const Instancia3SAT& f, Atribuicao& a) {
    std::vector<int> val(f.n + 1, -1);
    if (!buscar(f, val, 1)) return false;
    a.assign(f.n + 1, false);
    for (int i = 1; i <= f.n; i++) a[i] = (val[i] == 1);
    return true;
}

void salvarInstancia(const Instancia3SAT& f, const std::string& arquivo,
                     const std::string& comentario) {
    std::ofstream out(arquivo);
    if (!out) throw std::runtime_error("nao foi possivel criar " + arquivo);
    if (!comentario.empty()) out << "c " << comentario << "\n";
    out << "p cnf " << f.n << " " << f.clausulas.size() << "\n";
    for (const auto& c : f.clausulas)
        out << c[0] << " " << c[1] << " " << c[2] << " 0\n";
}