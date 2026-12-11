# TP1 — Reduções entre Problemas e NP-Completude (Vertex Cover)

Trabalho Prático da disciplina de Projeto e Análise de Algoritmos (PAA) — redução polinomial de **3-SAT** para **Vertex Cover**.

> **Nota sobre a entrega:** o código finalizado, os testes, os resultados experimentais (`resultados/resultados.csv`) e o `README.md` completo encontram-se na branch **`entrega-final`**.

## Divisão da dupla
- **Parte 1 (Redução e traduções):** `carregarInstancia`, `reduzir`, `ida`, `volta`
- **Parte 2 (Verificação e testes):** `verificar`, gerador/avaliador de 3-SAT e validação experimental

## Estrutura
- `src/`: código-fonte em C++17 (`main.cpp`, `sat.cpp`, `sat.h`, `tipos.h`, `vc.cpp`, `vc.h`)
- `amostras/`: instâncias `.cnf` de teste
- `Redução.pdf`: especificação formal da redução
- Branch `entrega-final`: versão final da implementação, resultados em CSV e documentação completa
