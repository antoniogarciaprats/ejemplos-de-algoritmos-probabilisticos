/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 2: Algoritmo de Held-Karp (Programación Dinámica con bitmasks)
 *              para resolver el TSP de forma exacta con reconstrucción de ruta.
 *
 * Complejidad temporal teórica:  O(n^2 * 2^n)
 * Complejidad espacial teórica:  O(n * 2^n)
 *
 * Compilación recomendada:
 *   gcc -O2 -Wall -Wextra -std=c11 tsp_held_karp.c -o tsp_held_karp
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX_N 22
#define INF 1000000000

static void resolver_held_karp(const char *titulo, int n, const int dist[MAX_N][MAX_N], const char *nombres[]) {
    if (n <= 0 || n > MAX_N) {
        fprintf(stderr, "Error: n=%d fuera del rango permitido [1, %d].\n", n, MAX_N);
        return;
    }

    const size_t num_masks = (size_t)1U << n;
    const size_t total_celdas = num_masks * (size_t)n;

    /* Tablas planas contiguas en memoria para mejor localidad de caché */
    long long *dp = (long long *)malloc(total_celdas * sizeof(long long));
    int *padre = (int *)malloc(total_celdas * sizeof(int));
    if (dp == NULL || padre == NULL) {
        fprintf(stderr, "Error: memoria insuficiente para n = %d.\n", n);
        free(dp);
        free(padre);
        return;
    }

    const long long DP_INF = (long long)INF * (MAX_N + 1);
    for (size_t i = 0; i < total_celdas; i++) {
        dp[i] = DP_INF;
        padre[i] = -1;
    }

    /* Estado inicial: solo se ha visitado la ciudad origen (0) */
    dp[(size_t)1U * (size_t)n + 0] = 0;

    for (size_t mask = 1; mask < num_masks; mask++) {
        if ((mask & 1U) == 0) {
            continue; /* Toda ruta válida comienza en la ciudad 0 */
        }
        size_t base = mask * (size_t)n;
        for (int u = 0; u < n; u++) {
            if ((mask & ((size_t)1U << u)) == 0) {
                continue;
            }
            long long costo_u = dp[base + (size_t)u];
            if (costo_u >= DP_INF) {
                continue;
            }

            /* Intentar extender la ruta desde u hacia una ciudad no visitada v */
            for (int v = 1; v < n; v++) {
                if ((mask & ((size_t)1U << v)) != 0) {
                    continue;
                }
                int arista = dist[u][v];
                if (arista >= INF) {
                    continue;
                }
                size_t next_mask = mask | ((size_t)1U << v);
                size_t idx_next = next_mask * (size_t)n + (size_t)v;
                long long candidato = costo_u + arista;
                if (candidato < dp[idx_next]) {
                    dp[idx_next] = candidato;
                    padre[idx_next] = u;
                }
            }
        }
    }

    /* Cierre del ciclo regresando desde cualquier nodo u al origen (0) */
    size_t full_mask = num_masks - 1;
    long long mejor_costo = DP_INF;
    int ultimo_nodo = -1;

    for (int u = 1; u < n; u++) {
        long long costo_u = dp[full_mask * (size_t)n + (size_t)u];
        int retorno = dist[u][0];
        if (costo_u < DP_INF && retorno < INF) {
            long long total = costo_u + retorno;
            if (total < mejor_costo) {
                mejor_costo = total;
                ultimo_nodo = u;
            }
        }
    }

    printf("=== %s (n = %d) ===\n", titulo, n);
    if (ultimo_nodo == -1) {
        printf("No existe un ciclo hamiltoniano factible.\n\n");
        free(dp);
        free(padre);
        return;
    }

    /* Reconstrucción inversa de la ruta óptima */
    int ruta[MAX_N];
    size_t mask_actual = full_mask;
    int nodo_actual = ultimo_nodo;
    for (int pos = n - 1; pos >= 1; pos--) {
        ruta[pos] = nodo_actual;
        int prev = padre[mask_actual * (size_t)n + (size_t)nodo_actual];
        mask_actual ^= ((size_t)1U << nodo_actual);
        nodo_actual = prev;
    }
    ruta[0] = 0;

    printf("Costo minimo optimo: %lld\n", mejor_costo);
    printf("Ruta optima: ");
    for (int i = 0; i < n; i++) {
        int idx = ruta[i];
        if (nombres != NULL) {
            printf("%d (%s) -> ", idx, nombres[idx]);
        } else {
            printf("%d -> ", idx);
        }
    }
    if (nombres != NULL) {
        printf("0 (%s)\n", nombres[0]);
    } else {
        printf("0\n");
    }

    size_t mem_bytes = total_celdas * (sizeof(long long) + sizeof(int));
    printf("Estados DP (n * 2^n): %zu | Memoria tablas DP: %.2f KB\n\n",
           total_celdas, (double)mem_bytes / 1024.0);

    free(dp);
    free(padre);
}

static void generar_matriz_lcg(int n, uint64_t semilla, int matriz[MAX_N][MAX_N]) {
    uint64_t estado = semilla & 0x7FFFFFFFULL;
    for (int i = 0; i < n; i++) {
        matriz[i][i] = 0;
        for (int j = i + 1; j < n; j++) {
            estado = (estado * 1103515245ULL + 12345ULL) & 0x7FFFFFFFULL;
            int w = 10 + (int)(estado % 90ULL);
            matriz[i][j] = w;
            matriz[j][i] = w;
        }
    }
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
    int matriz_fija[MAX_N][MAX_N] = {
        {  0,  18,  32,  25,  40,  29 },
        { 18,   0,  21,  34, INF,  37 },
        { 32,  21,   0,  16,  28,  23 },
        { 25,  34,  16,   0,  19,  31 },
        { 40, INF,  28,  19,   0,  15 },
        { 29,  37,  23,  31,  15,   0 }
    };
    resolver_held_karp("Red Logistica con Restriccion (1 <-> 4 bloqueada)", 6, matriz_fija, nombres);

    int matriz_lcg[MAX_N][MAX_N];
    generar_matriz_lcg(10, 42ULL, matriz_lcg);
    resolver_held_karp("Instancia Determinista LCG (semilla = 42, n = 10)", 10, matriz_lcg, NULL);

    generar_matriz_lcg(15, 42ULL, matriz_lcg);
    resolver_held_karp("Instancia Determinista LCG (semilla = 42, n = 15)", 15, matriz_lcg, NULL);

    return EXIT_SUCCESS;
}
