// main.cpp: harness de testes da redução 3-SAT -> Vertex Cover
//
// Uso:
//   ./programa                          suíte aleatória (gerada na memória)
//   ./programa arquivo.cnf              uma fórmula
//   ./programa pasta/                   todos os .cnf da pasta
//   ./programa --gerar [pasta]          grava a suíte aleatória em .cnf (padrão: testes)
//   ./programa --experimento [pasta] [csv]
//                                       roda a pasta e grava resultados em CSV
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "sat.h"
#include "vc.h"

namespace fs = std::filesystem;

// ---------- configuração da suíte aleatória ----------
struct Config { int n, m; };
static const Config CONFIGS[] = {{3, 12}, {3, 16}, {3, 20}, {4, 12}, {4, 20}, {5, 10}, {5, 20}};
static const int SEMENTES_POR_CONFIG = 4;

static unsigned semente(const Config& c, int s) { return 1000 * c.n + 10 * c.m + s; }
static std::string nomeBase(const Config& c, int s) {
    return "aleat_" + std::to_string(c.n) + "_" + std::to_string(c.m) + "_" + std::to_string(s);
}

// ---------- resultado de uma fórmula ----------
struct Resultado {
    std::string nome;
    int n = 0, m = 0, nv = 0, na = 0, k = 0;
    bool sat = false, vc = false, ok = true;
    long msSat = 0, msVC = 0;
};

static int falhas = 0;

static void conferir(bool cond, const std::string& msg) {
    if (!cond) { falhas++; std::cout << "    FALHA: " << msg << "\n"; }
}

// Referência para validar o solver de SAT em fórmulas pequenas: testa as 2^n atribuições.
static bool forcaBruta(const Instancia3SAT& f) {
    Atribuicao a(f.n + 1, false);
    for (long mask = 0; mask < (1L << f.n); mask++) {
        for (int i = 1; i <= f.n; i++) a[i] = (mask >> (i - 1)) & 1;
        if (avaliar(f, a)) return true;
    }
    return false;
}

// ---------- protocolo completo em uma fórmula ----------
static Resultado testarFormula(const Instancia3SAT& f, const std::string& nome) {
    using Relogio = std::chrono::steady_clock;
    auto ms = [](Relogio::time_point a, Relogio::time_point b) {
        return (long)std::chrono::duration_cast<std::chrono::milliseconds>(b - a).count();
    };

    Resultado r;
    r.nome = nome;
    r.n = f.n;
    r.m = (int)f.clausulas.size();
    int falhasAntes = falhas;

    // 1) classificar φ com o SAT solver
    Atribuicao aSat;
    auto t0 = Relogio::now();
    r.sat = resolverSAT(f, aSat);
    r.msSat = ms(t0, Relogio::now());
    if (r.sat) conferir(avaliar(f, aSat), "resolverSAT devolveu atribuicao que nao satisfaz");
    if (r.n <= 16) conferir(r.sat == forcaBruta(f), "resolverSAT discorda da forca bruta");

    // 2) reduzir
    InstanciaVC I = reduzir(f);
    r.nv = I.nv; r.na = (int)I.arestas.size(); r.k = I.k;
    conferir(r.nv == 2 * r.n + 3 * r.m, "numero de vertices != 2n+3m");
    conferir(r.na == r.n + 6 * r.m, "numero de arestas != n+6m");
    conferir(r.k == r.n + 2 * r.m, "k != n+2m");

    // 3) resolver I de forma exata
    Cobertura C2;
    t0 = Relogio::now();
    r.vc = resolverVC(I, C2);
    r.msVC = ms(t0, Relogio::now());

    // 4) equivalência: o alvo responde "sim" se e somente se φ é satisfatível
    conferir(r.vc == r.sat, "SAT e VC discordam");

    // 5) ida: atribuição que satisfaz -> cobertura aceita por verificar
    if (r.sat) {
        Cobertura C1 = ida(r.n, f.clausulas, I, aSat);
        conferir(verificar(I, C1), "cobertura da ida foi rejeitada por verificar");
        conferir(volta(r.n, f.clausulas, I, C1) == aSat, "volta(ida(a)) != a");
    }

    // 6) volta: cobertura do solver -> atribuição que satisfaz (avaliador independente)
    if (r.vc) {
        bool valida = verificar(I, C2);
        conferir(valida, "cobertura do resolverVC foi rejeitada por verificar");
        if (valida)
            conferir(avaliar(f, volta(r.n, f.clausulas, I, C2)),
                     "volta(cobertura do solver) nao satisfaz a formula");
    }

    r.ok = (falhas == falhasAntes);
    std::cout << std::left << std::setw(18) << nome
              << " n=" << std::setw(3) << r.n << " m=" << std::setw(3) << r.m
              << " SAT=" << (r.sat ? "sim" : "nao")
              << "  VC=" << (r.vc ? "sim" : "nao")
              << "  " << r.msVC << " ms\n";
    return r;
}

// ---------- utilidades ----------
static std::vector<fs::path> listarCnf(const fs::path& pasta) {
    std::vector<fs::path> arquivos;
    for (const auto& e : fs::directory_iterator(pasta))
        if (e.is_regular_file() && e.path().extension() == ".cnf")
            arquivos.push_back(e.path());
    std::sort(arquivos.begin(), arquivos.end());
    if (arquivos.empty())
        throw std::runtime_error("nenhum arquivo .cnf em " + pasta.string());
    return arquivos;
}

static int resumo(int total, int satisfativeis) {
    std::cout << "\nFormulas: " << total << "  satisfativeis: " << satisfativeis
              << "  insatisfativeis: " << total - satisfativeis << "\n"
              << (falhas ? "FALHAS: " + std::to_string(falhas)
                         : std::string("Todos os testes passaram")) << "\n";
    return falhas ? 1 : 0;
}

static void gerarSuite(const fs::path& pasta) {
    fs::create_directories(pasta);
    int gerados = 0;
    for (const auto& cfg : CONFIGS)
        for (int s = 1; s <= SEMENTES_POR_CONFIG; s++) {
            Instancia3SAT f = gerarAleatoria(cfg.n, cfg.m, semente(cfg, s));
            std::string comentario = "n=" + std::to_string(cfg.n) +
                                     " m=" + std::to_string(cfg.m) +
                                     " semente=" + std::to_string(semente(cfg, s));
            salvarInstancia(f, (pasta / (nomeBase(cfg, s) + ".cnf")).string(), comentario);
            gerados++;
        }
    std::cout << gerados << " formulas gravadas em " << pasta.string() << "\n";
}

static void executarExperimentosCSV(const fs::path& pasta, const fs::path& csv) {
    if (csv.has_parent_path()) fs::create_directories(csv.parent_path());
    std::ofstream out(csv);
    if (!out) throw std::runtime_error("nao foi possivel criar " + csv.string());

    out << "arquivo,n,m,vertices,arestas,k,sat,vc,ms_sat,ms_vc,ok\n";
    for (const auto& arq : listarCnf(pasta)) {
        std::string nome = arq.filename().string();
        try {
            Resultado r = testarFormula(carregarInstancia(arq.string()), nome);
            out << nome << ',' << r.n << ',' << r.m << ',' << r.nv << ',' << r.na << ','
                << r.k << ',' << r.sat << ',' << r.vc << ',' << r.msSat << ',' << r.msVC
                << ',' << r.ok << '\n';
        } catch (const std::exception& e) {
            falhas++;
            out << nome << ",,,,,,,,,,erro\n";
            std::cout << nome << ": erro de leitura: " << e.what() << "\n";
        }
    }
    std::cout << "\nCSV gravado em " << csv.string() << "\n";
}

// ---------- main ----------
int main(int argc, char** argv) {
    try {
        std::string modo = argc > 1 ? argv[1] : "";

        // modo gerar: ./programa --gerar [pasta]
        if (modo == "--gerar") {
            gerarSuite(argc > 2 ? argv[2] : "testes");
            return 0;
        }

        // modo experimento: ./programa --experimento [pasta] [csv]
        if (modo == "--experimento") {
            fs::path pasta = argc > 2 ? argv[2] : "testes";
            fs::path csv   = argc > 3 ? argv[3] : "resultados/resultados.csv";
            executarExperimentosCSV(pasta, csv);
            std::cout << (falhas ? "FALHAS: " + std::to_string(falhas)
                                 : std::string("Todos os testes passaram")) << "\n";
            return falhas ? 1 : 0;
        }

        // modo arquivo ou pasta: ./programa formula.cnf  |  ./programa testes/
        if (argc > 1) {
            fs::path caminho = argv[1];
            std::vector<fs::path> arquivos;
            if (fs::is_directory(caminho)) arquivos = listarCnf(caminho);
            else arquivos.push_back(caminho);

            int total = 0, satisfativeis = 0;
            for (const auto& arq : arquivos) {
                try {
                    if (testarFormula(carregarInstancia(arq.string()),
                                      arq.filename().string()).sat)
                        satisfativeis++;
                    total++;
                } catch (const std::exception& e) {
                    falhas++;
                    std::cout << arq.filename().string() << ": erro de leitura: " << e.what() << "\n";
                }
            }
            return resumo(total, satisfativeis);
        }

        // modo suíte aleatória (sem argumentos): gera na memória e testa
        int total = 0, satisfativeis = 0;
        for (const auto& cfg : CONFIGS)
            for (int s = 1; s <= SEMENTES_POR_CONFIG; s++) {
                Instancia3SAT f = gerarAleatoria(cfg.n, cfg.m, semente(cfg, s));
                if (testarFormula(f, nomeBase(cfg, s)).sat) satisfativeis++;
                total++;
            }
        return resumo(total, satisfativeis);
    } catch (const std::exception& e) {
        std::cerr << "erro: " << e.what() << "\n";
        return 2;
    }
}