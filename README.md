# Mobilidade Urbana com Grafos

Programa em C que ajuda a planejar a mobilidade de uma cidade. Os bairros são vértices de um grafo, as ruas são arestas e o peso é a distância. Começou como trabalho da disciplina de Algoritmos e Estruturas de Dados II do curso de Engenharia de Computação da UFCIRJ (antigo CEFET/RJ), em Petrópolis.

## O problema

No cenário do trabalho, a prefeitura de Pindamonhangaba quer analisar o mapa da cidade, encontrar as melhores rotas e construir uma ciclovia que ligue todos os bairros com o menor custo. Os mapas de exemplo são fictícios.

## O que o programa faz

| Opção | Pergunta | Algoritmo | Tempo |
| --- | --- | --- | --- |
| 1. Conectividade | Onde dá para chegar saindo de um bairro? Há bairros isolados? | Busca em profundidade e Union-Find | O(V + E) na busca |
| 2. Menor rota | Qual é o caminho mais curto entre dois bairros? | Dijkstra com fila de prioridade (min-heap) | O((V + E) log V) |
| 3. Ciclovia | Quais ruas ligam todos os bairros com o menor custo? | Kruskal com Union-Find | O(E log E) |

V é o número de bairros e E é o número de ruas.

## Como rodar

Você precisa do GCC.

```
gcc -std=c11 -O2 mobilidade.c -o mobilidade
./mobilidade exemplos/enunciado_1.txt
```

No Windows, o segundo comando é `.\mobilidade.exe exemplos\enunciado_1.txt`. Sem o arquivo, o programa pede os dados pelo teclado.

## Exemplo

```
Opcao: 2
Origem e destino: 1 5

Rotas bairro:
1 - 3 - 2 - 4 - 5
Custo: 10
```

```
Opcao: 3

Ciclovia:
(2, 3) (1)
(1, 3) (2)
(4, 5) (2)
(2, 4) (5)
Custo total: 10
```

## Formato do arquivo

A primeira linha tem quatro números: bairros, ruas, direcionado (0 ou 1) e ponderado (0 ou 1). Depois vem uma rua por linha, com origem, destino e distância. Os números podem ser separados por espaço ou vírgula.

```
5 7 0 1
1, 2, 4
1, 3, 2
2, 3, 1
2, 4, 5
3, 4, 8
3, 5, 10
4, 5, 2
```

- **Direcionado = 1:** as ruas são de mão única. A opção de ciclovia só funciona com ruas de mão dupla.
- **Ponderado = 0:** as ruas não têm distância, e cada uma vale 1.

A pasta `exemplos` tem os dois mapas do trabalho (o segundo tem bairros isolados) e um mapa com ruas de mão única.

## Decisões técnicas

- **Lista de adjacência:** uma cidade tem poucas ruas por bairro, então a lista gasta O(V + E) de memória, contra O(V²) de uma matriz.
- **Min-heap:** evita percorrer todos os bairros para achar o mais próximo.
- **Union-Find:** descobre rapidamente se uma rua formaria um ciclo na ciclovia.
- **DFS com pilha própria:** evita estourar a pilha de chamadas em cidades grandes.

## Testes

O script confere os dois exemplos do trabalho, compara o programa com soluções independentes em Python em 300 cidades aleatórias e testa entradas inválidas.

```
make teste
```

O relatório entregue na disciplina está em [docs/relatorio.pdf](docs/relatorio.pdf). Ele descreve a primeira versão do código.
