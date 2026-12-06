from pathlib import Path


def carregar_instancia(arquivo):
    """
    Lê uma instância 3-SAT no formato DIMACS CNF.
    Retorna (n, clausulas), onde cada cláusula é uma lista de inteiros.
    """
    n = 0
    clausulas = []

    with open(arquivo, "r", encoding="utf-8") as f:
        for linha in f:
            linha = linha.strip()
            if not linha or linha.startswith("c") or linha.startswith("%"):
                continue
            if linha.startswith("p"):
                partes = linha.split()
                n = int(partes[2])
                continue

            literais = [int(x) for x in linha.split() if int(x) != 0]
            if literais:
                clausulas.append(literais)

    return n, clausulas


if __name__ == "__main__":
    caminho = Path(__file__).resolve().parent / "amostras" / "exemplo.cnf"
    n, clausulas = carregar_instancia(caminho)
    print("n:", n)
    print("clausulas:", clausulas)