"""Compara o programa em C com soluções independentes em Python.

Uso: python3 testes/testar.py ./mobilidade
"""

import heapq
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

PROGRAMA = sys.argv[1]


def rodar(cidade, comandos):
    with tempfile.TemporaryDirectory() as pasta:
        arquivo = Path(pasta) / "cidade.txt"
        arquivo.write_text(cidade)
        resultado = subprocess.run(
            [PROGRAMA, str(arquivo)], input=comandos, capture_output=True, text=True, timeout=10
        )
    return resultado.returncode, resultado.stdout + resultado.stderr


def menor_distancia(n, ruas, direcionado, origem, destino):
    vizinhos = {i: [] for i in range(1, n + 1)}
    for a, b, d in ruas:
        vizinhos[a].append((b, d))
        if not direcionado:
            vizinhos[b].append((a, d))
    melhor, fila = {origem: 0}, [(0, origem)]
    while fila:
        dist, atual = heapq.heappop(fila)
        if dist > melhor[atual]:
            continue
        for b, d in vizinhos[atual]:
            if dist + d < melhor.get(b, float("inf")):
                melhor[b] = dist + d
                heapq.heappush(fila, (dist + d, b))
    return melhor


def custo_prim(n, ruas):
    """Árvore geradora mínima pelo algoritmo de Prim. None se o grafo não é conexo."""
    vizinhos = {i: [] for i in range(1, n + 1)}
    for a, b, d in ruas:
        vizinhos[a].append((d, b))
        vizinhos[b].append((d, a))
    dentro, fila, custo = set(), [(0, 1)], 0
    while fila:
        d, atual = heapq.heappop(fila)
        if atual in dentro:
            continue
        dentro.add(atual)
        custo += d
        for item in vizinhos[atual]:
            heapq.heappush(fila, item)
    return custo if len(dentro) == n else None


def testar_exemplos_do_enunciado():
    """Os dois exemplos do enunciado, com as respostas que ele dá."""
    exemplos = Path(__file__).resolve().parent.parent / "exemplos"

    _, saida = rodar((exemplos / "enunciado_1.txt").read_text(), "1\n1\n2\n1 5\n3\n0\n")
    for trecho in ("alcancaveis sao: 2, 3, 4, 5\n", "A cidade e toda conectada", "Nao ha bairros isolados",
                   "1 - 3 - 2 - 4 - 5\nCusto: 10\n",
                   "(1, 3) (2)", "(2, 3) (1)", "(2, 4) (5)", "(4, 5) (2)", "Custo total: 10"):
        assert trecho in saida, trecho

    _, saida = rodar((exemplos / "enunciado_2.txt").read_text(), "1\n1\n2\n1 5\n2\n1 3\n3\n0\n")
    for trecho in ("alcancaveis sao: 2, 3\n", "A cidade nao e toda conectada", "Conjunto 1: 1, 2, 3\n",
                   "Conjunto 2: 4, 5\n", "Nao existe rota do bairro 1 para o bairro 5",
                   "1 - 2 - 3\nCusto: 7\n", "A cidade nao e conectada"):
        assert trecho in saida, trecho
    print("exemplos do enunciado: ok")


def testar_aleatorios(quantidade=300):
    for semente in range(quantidade):
        random.seed(semente)
        n = random.randint(1, 40)
        direcionado = random.randint(0, 1)
        ruas = [(random.randint(1, n), random.randint(1, n), random.randint(0, 30))
                for _ in range(random.randint(0, 2 * n))]
        origem, destino = random.randint(1, n), random.randint(1, n)
        cidade = f"{n} {len(ruas)} {direcionado} 1\n" + "".join(f"{a} {b} {d}\n" for a, b, d in ruas)
        codigo, saida = rodar(cidade, f"1\n{origem}\n2\n{origem} {destino}\n3\n0\n")
        assert codigo == 0, saida

        melhor = menor_distancia(n, ruas, direcionado, origem, destino)
        chegou = re.search(r"alcancaveis sao:(.*)", saida)[1]
        assert {int(x) for x in re.findall(r"\d+", chegou)} == set(melhor) - {origem}, semente

        if destino in melhor:
            assert int(re.search(r"Custo: (\d+)", saida)[1]) == melhor[destino], semente
            rota = [int(x) for x in re.search(r"Rotas bairro:\n(.*)", saida)[1].split(" - ")]
            assert rota[0] == origem and rota[-1] == destino, semente
        else:
            assert "Nao existe rota" in saida, semente

        if direcionado:
            assert "mao dupla" in saida, semente
        else:
            custo = custo_prim(n, ruas)
            if custo is None:
                assert "nao e conectada" in saida and "conjuntos" in saida, semente
            else:
                assert int(re.search(r"Custo total: (\d+)", saida)[1]) == custo, semente
                assert "Nao ha bairros isolados" in saida, semente
    print(f"{quantidade} cidades aleatorias: ok")


def testar_entradas_invalidas():
    valida = "3 2 0 1\n1 2 4\n2 3 1\n"
    for cidade in ("", "abc\n", "0 0 0 1\n", "3 1 0 1\n1 9 4\n", "3 1 0 1\n1 2 -4\n", "3 2 0 1\n1 2 4\n", "3 1 0 1\n1 2\n"):
        codigo, _ = rodar(cidade, "0\n")
        assert codigo == 1, repr(cidade)
    for comandos in ("2\n1 9\n0\n", "2\n0 1\n0\n", "1\nabc\n0\n", "abc\n9\n0\n", ""):
        codigo, saida = rodar(valida, comandos)
        assert codigo == 0, repr(comandos)
        assert not comandos or "nvalida" in saida, repr(comandos)
    print("entradas invalidas: ok")


testar_exemplos_do_enunciado()
testar_aleatorios()
testar_entradas_invalidas()
