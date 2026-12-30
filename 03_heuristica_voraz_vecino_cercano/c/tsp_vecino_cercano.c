/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 3: Heurística Voraz del Vecino Más Cercano (Nearest Neighbor)
 *              para el Problema del Viajante (TSP) con rutas restringidas.
 *
 * Complejidad temporal teórica:  O(n^2)
 * Complejidad espacial teórica:  O(n) auxiliar
 *
 * Compilación recomendada:
 *   gcc -O2 -Wall -Wextra -std=c11 tsp_vecino_cercano.c -o tsp_vecino_cercano
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#define MAX_N 500
#define INF 1000000000

static bool vecino_mas_cercano(int n, const int *dist, int origen, int *ruta_out, long long *costo_out) {
    if (n <= 0 || origen < 0 || origen >= n) {
        return false;
    }

    bool *visitado = (bool *)calloc((size_t)n, sizeof(bool));
    if (visitado == NULL) {
        return false;
    }

    int actual = origen;
    visitado[actual] = true;
    ruta_out[0] = actual;
    long long costo_total = 0;

    for (int paso = 1; paso < n; paso++) {
        int mejor_vecino = -1;
        int mejor_dist = INF;

        for (int candidato = 0; candidato < n; candidato++) {
            if (visitado[candidato]) {
                continue;
            }
            int w = dist[actual * n + candidato];
            if (w < mejor_dist) {
                mejor_dist = w;
                mejor_vecino = candidato;
            }
        }

        if (mejor_vecino == -1) {
            /* Callejón sin salida debido a restricciones viales */
            free(visitado);
            return false;
        }

        visitado[mejor_vecino] = true;
        ruta_out[paso] = mejor_vecino;
        costo_total += mejor_dist;
        actual = mejor_vecino;
    }

    int retorno = dist[actual * n + origen];
    if (retorno >= INF) {
        free(visitado);
        return false;
    }

    *costo_out = costo_total + retorno;
    free(visitado);
    return true;
}

static int *generar_matriz_lcg(int n, uint64_t semilla) {
    int *matriz = (int *)calloc((size_t)n * (size_t)n, sizeof(int));
    if (matriz == NULL) {
        return NULL;
    }
    uint64_t estado = semilla & 0x7FFFFFFFULL;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            estado = (estado * 1103515245ULL + 12345ULL) & 0x7FFFFFFFULL;
            int w = 10 + (int)(estado % 90ULL);
            matriz[i * n + j] = w;
            matriz[j * n + i] = w;
        }
    }
    return matriz;
}

static void mostrar(const char *titulo, int n, const int *dist, const char *nombres[], int origen) {
    int *ruta = (int *)malloc((size_t)n * sizeof(int));
    long long costo = 0;
    if (ruta == NULL) {
        return;
    }

    printf("=== %s (n = %d, origen = %d) ===\n", titulo, n, origen);
    if (!vecino_mas_cercano(n, dist, origen, ruta, &costo)) {
        printf("La heuristica no encontro una ruta factible desde el origen %d.\n\n", origen);
        free(ruta);
        return;
    }

    printf("Costo heuristico: %lld\n", costo);
    printf("Ruta voraz: ");
    if (n <= 20) {
        for (int i = 0; i < n; i++) {
            if (nombres != NULL) {
                printf("%d (%s) -> ", ruta[i], nombres[ruta[i]]);
            } else {
                printf("%d -> ", ruta[i]);
            }
        }
        if (nombres != NULL) {
            printf("%d (%s)\n\n", origen, nombres[origen]);
        } else {
            printf("%d\n\n", origen);
        }
    } else {
        printf("%d -> %d -> %d -> ... -> %d -> %d (ruta de %d nodos)\n\n",
               ruta[0], ruta[1], ruta[2], ruta[n - 1], origen, n);
    }
    free(ruta);
}

int main(void) {
    const char *nombres[6] = {
        "Almacen Central",
        "Poligono Norte",
        "Puerto Logistico",
        "Centro Urbano",
        "Parque Tecnologico",
        "Estacion Sur"
    };
    const int matriz_fija[36] = {
         0,  18,  32,  25,  40,  29,
        18,   0,  21,  34, INF,  37,
        32,  21,   0,  16,  28,  23,
        25,  34,  16,   0,  19,  31,
        40, INF,  28,  19,   0,  15,
        29,  37,  23,  31,  15,   0
    };
    mostrar("Red Logistica con Restriccion (1 <-> 4 bloqueada)", 6, matriz_fija, nombres, 0);

    int *m10 = generar_matriz_lcg(10, 42ULL);
    if (m10 != NULL) {
        mostrar("Instancia Determinista LCG (semilla = 42, n = 10)", 10, m10, NULL, 0);
        free(m10);
    }

    int *m200 = generar_matriz_lcg(200, 42ULL);
    if (m200 != NULL) {
        mostrar("Instancia Escalable LCG (semilla = 42, n = 200)", 200, m200, NULL, 0);
        free(m200);
    }

    return EXIT_SUCCESS;
}
