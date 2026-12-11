# TP1 — Reduções entre Problemas e NP-Completude (Vertex Cover)

Trabalho Prático da disciplina de Projeto e Análise de Algoritmos (PAA) — redução polinomial de **3-SAT** para **Vertex Cover**, conforme a especificação formal em `Redução.pdf` e os requisitos de implementação do enunciado (`Tp1.pdf`).

## Divisão da dupla
- **Redução, leitura e traduções:** `carregarInstancia`, `reduzir`, `ida`, `volta`
- **Verificação, solvers e validação experimental:** `verificar`, `resolverVC`, `avaliar`, `gerarAleatoria`, `resolverSAT`, `salvarInstancia` e harness de testes em `main.cpp`

## Estrutura do repositório
```text
Trabalho-APA/
├── src/
│   ├── main.cpp      # Harness de testes, geração de suíte e exportação CSV
│   ├── sat.cpp       # Leitura DIMACS, avaliador, gerador aleatório e solver de 3-SAT
│   ├── sat.h         # Declarações das estruturas e funções de 3-SAT
│   ├── tipos.h       # Estruturas Instancia3SAT e InstanciaVC
│   ├── vc.cpp        # Redução 3-SAT -> Vertex Cover, ida, volta, verificador e solver
│   └── vc.h          # Declarações das funções de Vertex Cover e traduções
├── amostras/
│   ├── exemplo.cnf   # Exemplo simples de fórmula 3-CNF (n = 3, m = 2)
│   └── aleat_*.cnf   # Instâncias geradas para validação experimental
├── Redução.pdf       # Especificação teórica da redução e prova de corretude
└── README.md
```

## Resumo da redução implementada
Dada uma fórmula φ em 3-CNF com n variáveis e m cláusulas (com 3 literais sobre variáveis distintas por cláusula), a função `reduzir` constrói uma instância I = (G, k) de **Vertex Cover** em tempo O(n + m):
- **Vértices (2n + 3m):**
  - 2n vértices para as variáveis (2(i-1) representando x_i e 2(i-1)+1 representando ¬x_i);
  - 3m vértices agrupados em m triângulos (2n + 3j + p, com p ∈ {0, 1, 2}), um por cláusula.
- **Arestas (n + 6m):**
  - n arestas de variável ligando cada par {x_i, ¬x_i};
  - 3m arestas formando os m triângulos das cláusulas;
  - 3m arestas de ligação conectando cada vértice do triângulo ao vértice do literal correspondente.
- **Limite:** k = n + 2m

## Compilação

Compile todos os arquivos de `src/` utilizando C++17:

```bash
g++ -std=c++17 -Wall -Wextra -Isrc src/main.cpp src/sat.cpp src/vc.cpp -o programa
```

Para validar apenas a sintaxe sem gerar executável:

```bash
g++ -std=c++17 -Wall -Wextra -Isrc -fsyntax-only src/main.cpp src/sat.cpp src/vc.cpp
```

## Execução

O executável `programa` suporta os seguintes modos de uso:

- **Suíte aleatória em memória (padrão):**
  ```bash
  ./programa
  ```
- **Testar uma única fórmula `.cnf`:**
  ```bash
  ./programa amostras/exemplo.cnf
  ```
- **Testar todos os `.cnf` de uma pasta:**
  ```bash
  ./programa amostras/
  ```
- **Gerar suíte de arquivos `.cnf` em disco:**
  ```bash
  ./programa --gerar amostras
  ```
- **Executar experimento e salvar resultados em CSV:**
  ```bash
  ./programa --experimento amostras resultados/resultados.csv
  ```

## Protocolo de validação
Para cada instância testada, o harness em `src/main.cpp` executa:
1. Resolução exata de 3-SAT (`resolverSAT`) e conferência por força bruta para n ≤ 16;
2. Construção da instância de Vertex Cover (`reduzir`) e checagem das dimensões (2n + 3m vértices, n + 6m arestas e k = n + 2m);
3. Resolução exata de Vertex Cover (`resolverVC`) e verificação da equivalência (φ satisfatível ⟺ existe cobertura de tamanho ≤ k);
4. Validação da tradução `ida` com o verificador polinomial (`verificar`) e consistência com `volta`;
5. Validação da tradução `volta` sobre a cobertura encontrada pelo solver usando o avaliador independente (`avaliar`).
