/*
 * Sistema de planejamento de mobilidade urbana.
 *
 * A cidade e um grafo: bairros sao vertices e ruas sao arestas.
 *   1. Conectividade: busca em profundidade (DFS)
 *   2. Menor rota:    Dijkstra com fila de prioridade (min-heap)
 *   3. Ciclovia:      Kruskal com Union-Find (arvore geradora minima)
 */

#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INFINITO LLONG_MAX
#define TAM_LINHA 256
#define MAX_BAIRROS 1000000
#define MAX_RUAS 5000000

typedef struct {
    int bairroOrigem;
    int bairroDestino;
    int distancia;
} Rua;

typedef struct No {
    int bairroVizinho;
    int distancia;
    struct No *proximo;
} No;

typedef struct {
    int totalBairros;
    int totalRuas;
    bool ehDirecionado;
    No **vizinhos;   /* vizinhos[i] e a lista de bairros ligados ao bairro i */
    Rua *ruas;       /* todas as ruas em sequencia, usadas no Kruskal */
} Cidade;

/* Reserva memoria ja zerada e encerra o programa se faltar. */
static void *alocar(size_t quantidade, size_t tamanho) {
    void *memoria = calloc(quantidade > 0 ? quantidade : 1, tamanho);
    if (memoria == NULL) {
        fprintf(stderr, "Memoria insuficiente.\n");
        exit(EXIT_FAILURE);
    }
    return memoria;
}

/* ------------------------------------------------------------------ */
/* Grafo                                                              */
/* ------------------------------------------------------------------ */

static Cidade *criarCidade(int bairros, int ruas, bool direcionado) {
    Cidade *cidade = alocar(1, sizeof(Cidade));
    cidade->totalBairros = bairros;
    cidade->totalRuas = 0;
    cidade->ehDirecionado = direcionado;
    cidade->vizinhos = alocar(bairros, sizeof(No *));
    cidade->ruas = alocar(ruas, sizeof(Rua));
    return cidade;
}

static void adicionarVizinho(Cidade *cidade, int origem, int destino, int distancia) {
    No *novo = alocar(1, sizeof(No));
    novo->bairroVizinho = destino;
    novo->distancia = distancia;
    novo->proximo = cidade->vizinhos[origem];
    cidade->vizinhos[origem] = novo;
}

static void adicionarRua(Cidade *cidade, int origem, int destino, int distancia) {
    adicionarVizinho(cidade, origem, destino, distancia);
    if (!cidade->ehDirecionado) {
        adicionarVizinho(cidade, destino, origem, distancia);
    }
    cidade->ruas[cidade->totalRuas++] = (Rua){origem, destino, distancia};
}

static void liberarCidade(Cidade *cidade) {
    for (int i = 0; i < cidade->totalBairros; i++) {
        No *atual = cidade->vizinhos[i];
        while (atual != NULL) {
            No *remover = atual;
            atual = atual->proximo;
            free(remover);
        }
    }
    free(cidade->vizinhos);
    free(cidade->ruas);
    free(cidade);
}

/* ------------------------------------------------------------------ */
/* Union-Find: diz rapidamente se dois bairros estao no mesmo grupo   */
/* ------------------------------------------------------------------ */

typedef struct {
    int pai;
    int nivel;
} Conjunto;

static Conjunto *criarConjuntos(int total) {
    Conjunto *conjuntos = alocar(total, sizeof(Conjunto));
    for (int i = 0; i < total; i++) {
        conjuntos[i].pai = i;
    }
    return conjuntos;
}

static int encontrar(Conjunto conjuntos[], int i) {
    while (conjuntos[i].pai != i) {
        conjuntos[i].pai = conjuntos[conjuntos[i].pai].pai; /* encurta o caminho */
        i = conjuntos[i].pai;
    }
    return i;
}

/* Une dois grupos. Devolve false se ja eram o mesmo (a rua formaria um ciclo). */
static bool unir(Conjunto conjuntos[], int a, int b) {
    int raizA = encontrar(conjuntos, a);
    int raizB = encontrar(conjuntos, b);
    if (raizA == raizB) {
        return false;
    }
    if (conjuntos[raizA].nivel < conjuntos[raizB].nivel) {
        int troca = raizA;
        raizA = raizB;
        raizB = troca;
    }
    conjuntos[raizB].pai = raizA;
    if (conjuntos[raizA].nivel == conjuntos[raizB].nivel) {
        conjuntos[raizA].nivel++;
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* 1. Conectividade                                                   */
/* ------------------------------------------------------------------ */

/*
 * DFS com pilha propria em vez de recursao, para nao estourar a pilha do
 * programa em cidades grandes. Cada rua empilha um bairro no maximo 2 vezes.
 */
static void buscaProfundidade(const Cidade *cidade, int inicio, bool visitado[]) {
    int *pilha = alocar((size_t)cidade->totalRuas * 2 + 1, sizeof(int));
    int topo = 0;
    pilha[topo++] = inicio;

    while (topo > 0) {
        int atual = pilha[--topo];
        if (visitado[atual]) {
            continue;
        }
        visitado[atual] = true;
        for (No *no = cidade->vizinhos[atual]; no != NULL; no = no->proximo) {
            if (!visitado[no->bairroVizinho]) {
                pilha[topo++] = no->bairroVizinho;
            }
        }
    }
    free(pilha);
}

/* Separa os bairros em grupos ligados por ruas, sem olhar a mao das ruas. */
static void mostrarGrupos(const Cidade *cidade) {
    int total = cidade->totalBairros;
    Conjunto *conjuntos = criarConjuntos(total);
    int grupos = total;
    for (int i = 0; i < cidade->totalRuas; i++) {
        if (unir(conjuntos, cidade->ruas[i].bairroOrigem, cidade->ruas[i].bairroDestino)) {
            grupos--;
        }
    }

    if (grupos == 1) {
        printf("A cidade e toda conectada.\nNao ha bairros isolados.\n");
        free(conjuntos);
        return;
    }

    /* Encadeia os bairros de cada grupo para imprimir sem repetir buscas. */
    int *primeiro = alocar(total, sizeof(int));
    int *seguinte = alocar(total, sizeof(int));
    for (int i = 0; i < total; i++) {
        primeiro[i] = -1;
    }
    for (int i = total - 1; i >= 0; i--) {
        int raiz = encontrar(conjuntos, i);
        seguinte[i] = primeiro[raiz];
        primeiro[raiz] = i;
    }

    printf("A cidade nao e toda conectada.\nExistem %d conjuntos de bairros isolados:\n", grupos);
    int numero = 1;
    for (int i = 0; i < total; i++) {
        if (primeiro[encontrar(conjuntos, i)] == i) {
            printf("Conjunto %d: %d", numero++, i + 1);
            for (int b = seguinte[i]; b != -1; b = seguinte[b]) {
                printf(", %d", b + 1);
            }
            printf("\n");
        }
    }
    free(primeiro);
    free(seguinte);
    free(conjuntos);
}

static void analisarConectividade(const Cidade *cidade, int inicio) {
    bool *visitado = alocar(cidade->totalBairros, sizeof(bool));
    buscaProfundidade(cidade, inicio, visitado);

    printf("\nAnalise da conectividade:\nA partir do bairro %d, os bairros alcancaveis sao:", inicio + 1);
    int alcancados = 0;
    for (int i = 0; i < cidade->totalBairros; i++) {
        if (visitado[i] && i != inicio) {
            printf(alcancados > 0 ? ", %d" : " %d", i + 1);
            alcancados++;
        }
    }
    printf(alcancados > 0 ? "\n" : " nenhum\n");
    free(visitado);

    mostrarGrupos(cidade);
}

/* ------------------------------------------------------------------ */
/* 2. Menor rota                                                      */
/* ------------------------------------------------------------------ */

typedef struct {
    int bairro;
    long long distancia;
} ItemFila;

typedef struct {
    int tamanho;
    ItemFila *itens;
} FilaPrioridade;

static void trocarItens(ItemFila *a, ItemFila *b) {
    ItemFila troca = *a;
    *a = *b;
    *b = troca;
}

static void inserirNaFila(FilaPrioridade *fila, int bairro, long long distancia) {
    int i = fila->tamanho++;
    fila->itens[i] = (ItemFila){bairro, distancia};
    while (i > 0 && fila->itens[(i - 1) / 2].distancia > fila->itens[i].distancia) {
        trocarItens(&fila->itens[(i - 1) / 2], &fila->itens[i]);
        i = (i - 1) / 2;
    }
}

static ItemFila removerMenor(FilaPrioridade *fila) {
    ItemFila menor = fila->itens[0];
    fila->itens[0] = fila->itens[--fila->tamanho];

    int i = 0;
    while (true) {
        int filho = 2 * i + 1;
        if (filho + 1 < fila->tamanho && fila->itens[filho + 1].distancia < fila->itens[filho].distancia) {
            filho++;
        }
        if (filho >= fila->tamanho || fila->itens[i].distancia <= fila->itens[filho].distancia) {
            break;
        }
        trocarItens(&fila->itens[i], &fila->itens[filho]);
        i = filho;
    }
    return menor;
}

/* O caminho e guardado de tras para frente, entao e preciso inverter. */
static void mostrarCaminho(const int anterior[], int destino, int totalBairros) {
    int *caminho = alocar(totalBairros, sizeof(int));
    int passos = 0;
    for (int b = destino; b != -1; b = anterior[b]) {
        caminho[passos++] = b;
    }
    for (int i = passos - 1; i >= 0; i--) {
        printf(i > 0 ? "%d - " : "%d\n", caminho[i] + 1);
    }
    free(caminho);
}

static void calcularMenorRota(const Cidade *cidade, int origem, int destino) {
    int total = cidade->totalBairros;
    long long *distancia = alocar(total, sizeof(long long));
    int *anterior = alocar(total, sizeof(int));
    for (int i = 0; i < total; i++) {
        distancia[i] = INFINITO;
        anterior[i] = -1;
    }

    /* Cada rua entra na fila no maximo 2 vezes, e a origem entra 1 vez. */
    FilaPrioridade fila = {0, alocar((size_t)cidade->totalRuas * 2 + 1, sizeof(ItemFila))};
    distancia[origem] = 0;
    inserirNaFila(&fila, origem, 0);

    while (fila.tamanho > 0) {
        ItemFila atual = removerMenor(&fila);
        if (atual.bairro == destino) {
            break;
        }
        if (atual.distancia > distancia[atual.bairro]) {
            continue; /* ja existe um caminho melhor ate este bairro */
        }
        for (No *no = cidade->vizinhos[atual.bairro]; no != NULL; no = no->proximo) {
            long long nova = atual.distancia + no->distancia;
            if (nova < distancia[no->bairroVizinho]) {
                distancia[no->bairroVizinho] = nova;
                anterior[no->bairroVizinho] = atual.bairro;
                inserirNaFila(&fila, no->bairroVizinho, nova);
            }
        }
    }

    printf("\nRotas bairro:\n");
    if (distancia[destino] == INFINITO) {
        printf("Nao existe rota do bairro %d para o bairro %d.\n", origem + 1, destino + 1);
    } else {
        mostrarCaminho(anterior, destino, total);
        printf("Custo: %lld\n", distancia[destino]);
    }
    free(fila.itens);
    free(distancia);
    free(anterior);
}

/* ------------------------------------------------------------------ */
/* 3. Ciclovia                                                        */
/* ------------------------------------------------------------------ */

static int compararRuas(const void *a, const void *b) {
    int x = ((const Rua *)a)->distancia;
    int y = ((const Rua *)b)->distancia;
    return (x > y) - (x < y);
}

static void planejarCiclovia(Cidade *cidade) {
    if (cidade->ehDirecionado) {
        printf("\nA ciclovia so pode ser planejada com ruas de mao dupla.\n");
        return;
    }

    int necessarias = cidade->totalBairros - 1;
    Rua *escolhidas = alocar(necessarias, sizeof(Rua));
    Conjunto *conjuntos = criarConjuntos(cidade->totalBairros);
    int total = 0;
    long long custo = 0;

    qsort(cidade->ruas, cidade->totalRuas, sizeof(Rua), compararRuas);
    for (int i = 0; i < cidade->totalRuas && total < necessarias; i++) {
        Rua rua = cidade->ruas[i];
        if (unir(conjuntos, rua.bairroOrigem, rua.bairroDestino)) {
            escolhidas[total++] = rua;
            custo += rua.distancia;
        }
    }

    printf("\nCiclovia:\n");
    if (total < necessarias) {
        printf("A cidade nao e conectada.\n");
    } else {
        for (int i = 0; i < total; i++) {
            printf("(%d, %d) (%d)\n", escolhidas[i].bairroOrigem + 1,
                   escolhidas[i].bairroDestino + 1, escolhidas[i].distancia);
        }
        printf("Custo total: %lld\n", custo);
    }
    free(conjuntos);
    free(escolhidas);
}

/* ------------------------------------------------------------------ */
/* Leitura dos dados                                                  */
/* ------------------------------------------------------------------ */

/*
 * Le uma linha com ate "maximo" numeros, separados por espaco ou virgula.
 * Devolve quantos numeros leu, 0 se a linha for invalida ou -1 no fim da entrada.
 */
static int lerNumeros(FILE *entrada, int numeros[], int maximo) {
    char linha[TAM_LINHA];
    do {
        if (fgets(linha, sizeof(linha), entrada) == NULL) {
            return -1;
        }
    } while (linha[strspn(linha, " ,\t\r\n")] == '\0'); /* pula linhas vazias */

    int lidos = 0;
    for (char *parte = strtok(linha, " ,\t\r\n"); parte != NULL; parte = strtok(NULL, " ,\t\r\n")) {
        char *fim;
        long valor = strtol(parte, &fim, 10);
        if (*fim != '\0' || lidos == maximo || valor > INT_MAX || valor < INT_MIN) {
            return 0;
        }
        numeros[lidos++] = (int)valor;
    }
    return lidos;
}

static Cidade *lerCidade(FILE *entrada) {
    int dados[4];
    if (lerNumeros(entrada, dados, 4) != 4 || dados[0] < 1 || dados[0] > MAX_BAIRROS ||
        dados[1] < 0 || dados[1] > MAX_RUAS || dados[2] < 0 || dados[2] > 1 || dados[3] < 0 || dados[3] > 1) {
        fprintf(stderr, "Primeira linha invalida. Use: bairros ruas direcionado(0/1) ponderado(0/1)\n");
        return NULL;
    }

    int ruas = dados[1];
    int esperados = dados[3] ? 3 : 2;
    Cidade *cidade = criarCidade(dados[0], ruas, dados[2]);

    for (int i = 0; i < ruas; i++) {
        int rua[3] = {0, 0, 1};
        if (lerNumeros(entrada, rua, esperados) != esperados || rua[0] < 1 || rua[0] > cidade->totalBairros ||
            rua[1] < 1 || rua[1] > cidade->totalBairros || rua[2] < 0) {
            fprintf(stderr, "Rua %d invalida. Use: origem destino%s\n", i + 1,
                    esperados == 3 ? " distancia (sem valores negativos)" : "");
            liberarCidade(cidade);
            return NULL;
        }
        adicionarRua(cidade, rua[0] - 1, rua[1] - 1, rua[2]);
    }
    return cidade;
}

/* Pergunta um ou mais bairros e ja converte para indices que comecam em 0. */
static bool perguntarBairros(const Cidade *cidade, const char *pergunta, int bairros[], int quantidade) {
    printf("%s: ", pergunta);
    fflush(stdout);
    bool validos = lerNumeros(stdin, bairros, quantidade) == quantidade;
    for (int i = 0; validos && i < quantidade; i++) {
        validos = bairros[i] >= 1 && bairros[i] <= cidade->totalBairros;
        bairros[i]--;
    }
    if (!validos) {
        printf("\nEntrada invalida. Os bairros vao de 1 a %d.\n", cidade->totalBairros);
    }
    return validos;
}

static void executarMenu(Cidade *cidade) {
    while (true) {
        printf("\n=== PLANEJAMENTO URBANO ===\n"
               "1. Analisar conectividade\n"
               "2. Calcular menor rota\n"
               "3. Planejar ciclovia\n"
               "0. Sair\n"
               "Opcao: ");
        fflush(stdout);

        int opcao, bairros[2];
        int lidos = lerNumeros(stdin, &opcao, 1);
        if (lidos == -1 || (lidos == 1 && opcao == 0)) {
            printf("\n");
            return;
        }
        if (lidos == 1 && opcao == 1) {
            if (perguntarBairros(cidade, "Bairro inicial", bairros, 1)) {
                analisarConectividade(cidade, bairros[0]);
            }
        } else if (lidos == 1 && opcao == 2) {
            if (perguntarBairros(cidade, "Origem e destino", bairros, 2)) {
                calcularMenorRota(cidade, bairros[0], bairros[1]);
            }
        } else if (lidos == 1 && opcao == 3) {
            planejarCiclovia(cidade);
        } else {
            printf("\nOpcao invalida.\n");
        }
    }
}

int main(int argc, char *argv[]) {
    FILE *entrada = stdin;
    if (argc > 1) {
        entrada = fopen(argv[1], "r");
        if (entrada == NULL) {
            fprintf(stderr, "Nao foi possivel abrir o arquivo %s\n", argv[1]);
            return EXIT_FAILURE;
        }
    } else {
        printf("Digite: bairros ruas direcionado(0/1) ponderado(0/1)\n"
               "Depois, uma rua por linha: origem destino distancia\n");
    }

    Cidade *cidade = lerCidade(entrada);
    if (entrada != stdin) {
        fclose(entrada);
    }
    if (cidade == NULL) {
        return EXIT_FAILURE;
    }

    executarMenu(cidade);
    liberarCidade(cidade);
    return EXIT_SUCCESS;
}
