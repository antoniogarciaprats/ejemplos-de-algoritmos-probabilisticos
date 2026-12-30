/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 4: Instrumentación de rendimiento (tiempo en ms y memoria RAM en KB)
 *              para los tres paradigmas TSP sobre instancias deterministas LCG.
 *
 * Salida: formato CSV en stdout (redirigible a resultados_c.csv):
 *   lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb
 *
 * Nota sobre medición de memoria:
 *   - memoria_alg_kb: bytes reservados explícitamente por las estructuras clave
 *                     del algoritmo (permite observar la curva teórica O(n) / O(n*2^n)).
 *   - rss_pico_kb:    pico acumulado del proceso (RSS) reportado por el SO.
 *
 * Compilación (Linux/macOS):
 *   gcc -O2 -Wall -Wextra -std=c11 benchmark_tsp.c -o benchmark_tsp
 * Ejecución:
 *   ./benchmark_tsp > resultados_c.csv
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

#define INF 1000000000
#define SEMILLA_BASE 42ULL

static double tiempo_monotonico_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static double obtener_rss_pico_kb(void) {
#if defined(__unix__) || defined(__APPLE__)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
#ifdef __APPLE__
        return (double)usage.ru_maxrss / 1024.0; /* macOS reporta bytes */
#else
        return (double)usage.ru_maxrss;          /* Linux reporta kilobytes */
#endif
    }
#endif
    return 0.0;
}

static int *generar_matriz_lcg(int n, uint64_t semilla) {
    int *m = (int *)calloc((size_t)n * (size_t)n, sizeof(int));
    if (m == NULL) {
        return NULL;
    }
    uint64_t estado = semilla & 0x7FFFFFFFULL;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            estado = (estado * 1103515245ULL + 12345ULL) & 0x7FFFFFFFULL;
            int w = 10 + (int)(estado % 90ULL);
            m[i * n + j] = w;
            m[j * n + i] = w;
        }
    }
    return m;
}

/* --- Backtracking --- */
typedef struct {
    int n;
    const int *dist;
    bool *visitado;
    long long mejor_costo;
    bool encontrado;
} CtxBT;

static void bt_rec(CtxBT *ctx, int nivel, int actual, long long costo) {
    if (nivel == ctx->n) {
        int ret = ctx->dist[actual * ctx->n + 0];
        if (ret < INF && costo + ret < ctx->mejor_costo) {
            ctx->mejor_costo = costo + ret;
            ctx->encontrado = true;
        }
        return;
    }
    const int *fila = ctx->dist + actual * ctx->n;
    for (int sig = 1; sig < ctx->n; sig++) {
        if (ctx->visitado[sig]) continue;
        int w = fila[sig];
        if (w >= INF) continue;
        long long nc = costo + w;
        if (ctx->encontrado && nc >= ctx->mejor_costo) continue;
        ctx->visitado[sig] = true;
        bt_rec(ctx, nivel + 1, sig, nc);
        ctx->visitado[sig] = false;
    }
}

static long long medir_backtracking(int n, const int *dist, size_t *mem_bytes) {
    bool *visitado = (bool *)calloc((size_t)n, sizeof(bool));
    if (visitado == NULL) return -1;
    visitado[0] = true;
    CtxBT ctx = { n, dist, visitado, (long long)INF * (n + 1), false };
    bt_rec(&ctx, 1, 0, 0);
    *mem_bytes = (size_t)n * sizeof(bool) + (size_t)n * sizeof(void *); /* visitado + cota de pila */
    free(visitado);
    return ctx.encontrado ? ctx.mejor_costo : -1;
}

/* --- Held-Karp (Programación Dinámica) --- */
static long long medir_held_karp(int n, const int *dist, size_t *mem_bytes) {
    const size_t num_masks = (size_t)1U << n;
    const size_t total = num_masks * (size_t)n;
    const long long DP_INF = (long long)INF * (n + 1);
    long long *dp = (long long *)malloc(total * sizeof(long long));
    if (dp == NULL) return -1;
    for (size_t i = 0; i < total; i++) dp[i] = DP_INF;
    dp[(size_t)1U * (size_t)n + 0] = 0;

    for (size_t mask = 1; mask < num_masks; mask++) {
        if ((mask & 1U) == 0) continue;
        size_t base = mask * (size_t)n;
        for (int u = 0; u < n; u++) {
            if ((mask & ((size_t)1U << u)) == 0) continue;
            long long cu = dp[base + (size_t)u];
            if (cu >= DP_INF) continue;
            const int *fila = dist + u * n;
            for (int v = 1; v < n; v++) {
                if ((mask & ((size_t)1U << v)) != 0) continue;
                int w = fila[v];
                if (w >= INF) continue;
                size_t idx = (mask | ((size_t)1U << v)) * (size_t)n + (size_t)v;
                if (cu + w < dp[idx]) dp[idx] = cu + w;
            }
        }
    }

    size_t full = num_masks - 1;
    long long mejor = DP_INF;
    for (int u = 1; u < n; u++) {
        long long cu = dp[full * (size_t)n + (size_t)u];
        int ret = dist[u * n + 0];
        if (cu < DP_INF && ret < INF && cu + ret < mejor) mejor = cu + ret;
    }

    *mem_bytes = total * sizeof(long long);
    free(dp);
    return (mejor < DP_INF) ? mejor : -1;
}

/* --- Vecino Más Cercano (Heurística Voraz) --- */
static long long medir_vecino_cercano(int n, const int *dist, size_t *mem_bytes) {
    bool *visitado = (bool *)calloc((size_t)n, sizeof(bool));
    if (visitado == NULL) return -1;
    int actual = 0;
    visitado[0] = true;
    long long costo = 0;

    for (int paso = 1; paso < n; paso++) {
        int mejor_v = -1;
        int mejor_d = INF;
        const int *fila = dist + actual * n;
        for (int v = 0; v < n; v++) {
            if (!visitado[v] && fila[v] < mejor_d) {
                mejor_d = fila[v];
                mejor_v = v;
            }
        }
        if (mejor_v == -1) {
            free(visitado);
            return -1;
        }
        visitado[mejor_v] = true;
        costo += mejor_d;
        actual = mejor_v;
    }
    int ret = dist[actual * n + 0];
    *mem_bytes = (size_t)n * sizeof(bool);
    free(visitado);
    return (ret < INF) ? costo + ret : -1;
}

int main(void) {
    printf("lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb\n");

    const int ns_bt[] = {4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
    const int num_bt = (int)(sizeof(ns_bt) / sizeof(ns_bt[0]));
    for (int i = 0; i < num_bt; i++) {
        int n = ns_bt[i];
        int *dist = generar_matriz_lcg(n, SEMILLA_BASE);
        size_t mem_bytes = 0;
        double t0 = tiempo_monotonico_ms();
        long long costo = medir_backtracking(n, dist, &mem_bytes);
        double dt = tiempo_monotonico_ms() - t0;
        printf("C,Backtracking,%d,%lld,%.4f,%.3f,%.1f\n",
               n, costo, dt, (double)mem_bytes / 1024.0, obtener_rss_pico_kb());
        free(dist);
    }

    const int ns_hk[] = {4, 6, 8, 10, 12, 14, 15, 16, 17};
    const int num_hk = (int)(sizeof(ns_hk) / sizeof(ns_hk[0]));
    for (int i = 0; i < num_hk; i++) {
        int n = ns_hk[i];
        int *dist = generar_matriz_lcg(n, SEMILLA_BASE);
        size_t mem_bytes = 0;
        double t0 = tiempo_monotonico_ms();
        long long costo = medir_held_karp(n, dist, &mem_bytes);
        double dt = tiempo_monotonico_ms() - t0;
        printf("C,Held-Karp,%d,%lld,%.4f,%.3f,%.1f\n",
               n, costo, dt, (double)mem_bytes / 1024.0, obtener_rss_pico_kb());
        free(dist);
    }

    const int ns_nn[] = {4, 8, 12, 16, 25, 50, 100, 200, 400};
    const int num_nn = (int)(sizeof(ns_nn) / sizeof(ns_nn[0]));
    for (int i = 0; i < num_nn; i++) {
        int n = ns_nn[i];
        int *dist = generar_matriz_lcg(n, SEMILLA_BASE);
        size_t mem_bytes = 0;
        /* Repeticiones para reducir ruido del temporizador en algoritmos muy rápidos */
        int reps = (n <= 50) ? 200 : 20;
        long long costo = 0;
        double t0 = tiempo_monotonico_ms();
        for (int r = 0; r < reps; r++) {
            costo = medir_vecino_cercano(n, dist, &mem_bytes);
        }
        double dt = (tiempo_monotonico_ms() - t0) / (double)reps;
        printf("C,VecinoMasCercano,%d,%lld,%.6f,%.3f,%.1f\n",
               n, costo, dt, (double)mem_bytes / 1024.0, obtener_rss_pico_kb());
        free(dist);
    }

    return EXIT_SUCCESS;
}
