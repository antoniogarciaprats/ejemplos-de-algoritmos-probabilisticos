/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 1: Problema del Viajante (TSP) mediante Fuerza Bruta / Backtracking
 *              con poda por cota superior y soporte de rutas restringidas.
 *
 * Complejidad temporal teórica:  O((n - 1)!) en el peor caso (con poda mejora
 *                                sustancialmente en la práctica).
 * Complejidad espacial teórica:  O(n) adicional para la pila de recursión,
 *                                vector de visitados y ruta actual.
 *
 * Compilación recomendada (GCC / Clang):
 *   gcc -O2 -Wall -Wextra -std=c11 tsp_backtracking.c -o tsp_backtracking
 * Ejecución:
 *   ./tsp_backtracking
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#define MAX_N 20
#define INF 1000000000

typedef struct {
    int n;
    int dist[MAX_N][MAX_N];
    bool visitado[MAX_N];
    int ruta_actual[MAX_N];
    int mejor_ruta[MAX_N];
    long long mejor_costo;
    long long nodos_explorados;
    long long podas_realizadas;
    bool encontrado;
} ContextoTSP;

static void backtracking_tsp(ContextoTSP *ctx, int nivel, int ciudad_actual, long long costo_actual) {
    ctx->nodos_explorados++;

    /* Caso base: se han visitado las n ciudades; intentar regresar al origen (0) */
    if (nivel == ctx->n) {
        int costo_retorno = ctx->dist[ciudad_actual][0];
        if (costo_retorno < INF) {
            long long costo_total = costo_actual + costo_retorno;
            if (costo_total < ctx->mejor_costo) {
                ctx->mejor_costo = costo_total;
                ctx->encontrado = true;
                for (int i = 0; i < ctx->n; i++) {
                    ctx->mejor_ruta[i] = ctx->ruta_actual[i];
                }
            }
        }
        return;
    }

    /* Exploración de ciudades pendientes */
    for (int siguiente = 1; siguiente < ctx->n; siguiente++) {
        if (ctx->visitado[siguiente]) {
            continue;
        }
        int costo_arista = ctx->dist[ciudad_actual][siguiente];
        if (costo_arista >= INF) {
            /* Arista restringida o intransitable */
            continue;
        }

        long long nuevo_costo = costo_actual + costo_arista;

        /* Poda por cota superior: si ya igualamos o superamos la mejor solución, descartar rama */
        if (ctx->encontrado && nuevo_costo >= ctx->mejor_costo) {
            ctx->podas_realizadas++;
            continue;
        }

        ctx->visitado[siguiente] = true;
        ctx->ruta_actual[nivel] = siguiente;

        backtracking_tsp(ctx, nivel + 1, siguiente, nuevo_costo);

        /* Retroceso (backtrack): restaurar el estado antes de probar otra rama */
        ctx->visitado[siguiente] = false;
    }
}

static void resolver_instancia(const char *titulo, int n, const int matriz[MAX_N][MAX_N], const char *nombres[]) {
    ContextoTSP ctx;
    ctx.n = n;
    ctx.mejor_costo = (long long)INF * (MAX_N + 1);
    ctx.nodos_explorados = 0;
    ctx.podas_realizadas = 0;
    ctx.encontrado = false;

    for (int i = 0; i < n; i++) {
        ctx.visitado[i] = false;
        ctx.ruta_actual[i] = -1;
        ctx.mejor_ruta[i] = -1;
        for (int j = 0; j < n; j++) {
            ctx.dist[i][j] = matriz[i][j];
        }
    }

    /* Fijamos la ciudad 0 como origen para eliminar simetría cíclica (de n! a (n-1)!) */
    ctx.visitado[0] = true;
    ctx.ruta_actual[0] = 0;

    backtracking_tsp(&ctx, 1, 0, 0);

    printf("=== %s (n = %d) ===\n", titulo, n);
    if (!ctx.encontrado) {
        printf("No existe un ciclo hamiltoniano factible con las restricciones dadas.\n\n");
        return;
    }

    printf("Costo minimo optimo: %lld\n", ctx.mejor_costo);
    printf("Ruta optima: ");
    for (int i = 0; i < n; i++) {
        int idx = ctx.mejor_ruta[i];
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
    printf("Nodos explorados: %lld | Podas realizadas: %lld\n\n",
           ctx.nodos_explorados, ctx.podas_realizadas);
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
    /* Caso 1: Red logística fija de 6 nodos con restricción vial entre nodo 1 y 4 */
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
    resolver_instancia("Red Logistica con Restriccion (1 <-> 4 bloqueada)", 6, matriz_fija, nombres);

    /* Caso 2: Instancia determinista reproducible entre C, C++, Java y Python (n = 10, semilla = 42) */
    int matriz_lcg[MAX_N][MAX_N];
    generar_matriz_lcg(10, 42ULL, matriz_lcg);
    resolver_instancia("Instancia Determinista LCG (semilla = 42)", 10, matriz_lcg, NULL);

    return EXIT_SUCCESS;
}
