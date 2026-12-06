#include "../src/sat.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

Instancia3SAT carregarInstancia(const std::string& arquivo) {
    std::ifstream in(arquivo);
    if (!in.is_open()) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo: " + arquivo);
    }

    Instancia3SAT inst;
    inst.n = 0;

    std::string linha;
    while (std::getline(in, linha)) {
        size_t inicio = linha.find_first_not_of(" \t\r\n");
        if (inicio == std::string::npos) {
            continue;
        }
        linha = linha.substr(inicio);

        if (linha[0] == 'c' || linha[0] == '%') {
            continue;
        }

        if (linha[0] == 'p') {
            std::istringstream iss(linha);
            std::string p, cnf;
            int m = 0;
            if (iss >> p >> cnf >> inst.n >> m) {
                inst.clausulas.reserve(m);
            }
            continue;
        }

        std::istringstream iss(linha);
        int lit = 0;
        std::vector<int> lits;
        while (iss >> lit) {
            if (lit == 0) {
                break;
            }
            lits.push_back(lit);
        }

        if (lits.size() == 3) {
            inst.clausulas.push_back({lits[0], lits[1], lits[2]});
        }
    }

    return inst;
}