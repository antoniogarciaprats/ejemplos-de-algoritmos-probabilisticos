/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 4: Instrumentación de rendimiento en C++17 (std::chrono + getrusage)
 *              para los tres paradigmas TSP sobre instancias deterministas LCG.
 *
 * Salida CSV en stdout:
 *   lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb
 *
 * Compilación:
 *   g++ -O2 -Wall -Wextra -std=c++17 benchmark_tsp.cpp -o benchmark_tsp
 * Ejecución:
 *   ./benchmark_tsp > resultados_cpp.csv
 */

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

constexpr int INF = 1'000'000'000;
constexpr std::uint64_t SEMILLA_BASE = 42ULL;

double obtener_rss_pico_kb() {
#if defined(__unix__) || defined(__APPLE__)
    struct rusage usage {};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
#ifdef __APPLE__
        return static_cast<double>(usage.ru_maxrss) / 1024.0;
#else
        return static_cast<double>(usage.ru_maxrss);
#endif
    }
#endif
    return 0.0;
}

std::vector<int> generar_matriz_lcg(int n, std::uint64_t semilla) {
    std::vector<int> m(static_cast<std::size_t>(n) * n, 0);
    std::uint64_t estado = semilla & 0x7FFFFFFFULL;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            estado = (estado * 1103515245ULL + 12345ULL) & 0x7FFFFFFFULL;
            int w = 10 + static_cast<int>(estado % 90ULL);
            m[i * n + j] = w;
            m[j * n + i] = w;
        }
    }
    return m;
}

long long medir_backtracking(int n, const std::vector<int>& dist, std::size_t& mem_bytes) {
    std::vector<char> visitado(n, 0);
    visitado[0] = 1;
    long long mejor = std::numeric_limits<long long>::max();
    bool encontrado = false;

    auto dfs = [&](auto&& self, int nivel, int actual, long long costo) -> void {
        if (nivel == n) {
            const int ret = dist[actual * n];
            if (ret < INF && costo + ret < mejor) {
                mejor = costo + ret;
                encontrado = true;
            }
            return;
        }
        const int base = actual * n;
        for (int sig = 1; sig < n; ++sig) {
            if (visitado[sig]) continue;
            const int w = dist[base + sig];
            if (w >= INF) continue;
            const long long nc = costo + w;
            if (encontrado && nc >= mejor) continue;
            visitado[sig] = 1;
            self(self, nivel + 1, sig, nc);
            visitado[sig] = 0;
        }
    };

    dfs(dfs, 1, 0, 0);
    mem_bytes = static_cast<std::size_t>(n) * (sizeof(char) + sizeof(void*));
    return encontrado ? mejor : -1;
}

long long medir_held_karp(int n, const std::vector<int>& dist, std::size_t& mem_bytes) {
    const std::size_t num_masks = static_cast<std::size_t>(1) << n;
    const std::size_t total = num_masks * static_cast<std::size_t>(n);
    constexpr long long DP_INF = std::numeric_limits<long long>::max() / 4;
    std::vector<long long> dp(total, DP_INF);
    dp[static_cast<std::size_t>(n)] = 0;

    for (std::size_t mask = 1; mask < num_masks; ++mask) {
        if ((mask & 1U) == 0) continue;
        const std::size_t base = mask * static_cast<std::size_t>(n);
        for (int u = 0; u < n; ++u) {
            if ((mask & (static_cast<std::size_t>(1) << u)) == 0) continue;
            const long long cu = dp[base + u];
            if (cu >= DP_INF) continue;
            const int row = u * n;
            for (int v = 1; v < n; ++v) {
                if ((mask & (static_cast<std::size_t>(1) << v)) != 0) continue;
                const int w = dist[row + v];
                if (w >= INF) continue;
                const std::size_t idx = (mask | (static_cast<std::size_t>(1) << v)) * n + v;
                if (cu + w < dp[idx]) dp[idx] = cu + w;
            }
        }
    }

    const std::size_t full = num_masks - 1;
    long long mejor = DP_INF;
    for (int u = 1; u < n; ++u) {
        const long long cu = dp[full * n + u];
        const int ret = dist[u * n];
        if (cu < DP_INF && ret < INF && cu + ret < mejor) mejor = cu + ret;
    }

    mem_bytes = total * sizeof(long long);
    return (mejor < DP_INF) ? mejor : -1;
}

long long medir_vecino_cercano(int n, const std::vector<int>& dist, std::size_t& mem_bytes) {
    std::vector<char> visitado(n, 0);
    int actual = 0;
    visitado[0] = 1;
    long long costo = 0;

    for (int paso = 1; paso < n; ++paso) {
        int mejor_v = -1;
        int mejor_d = INF;
        const int base = actual * n;
        for (int v = 0; v < n; ++v) {
            if (!visitado[v] && dist[base + v] < mejor_d) {
                mejor_d = dist[base + v];
                mejor_v = v;
            }
        }
        if (mejor_v == -1) return -1;
        visitado[mejor_v] = 1;
        costo += mejor_d;
        actual = mejor_v;
    }
    const int ret = dist[actual * n];
    mem_bytes = static_cast<std::size_t>(n) * sizeof(char);
    return (ret < INF) ? costo + ret : -1;
}

int main() {
    using clock = std::chrono::steady_clock;
    std::cout << "lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb\n";

    for (int n : {4, 5, 6, 7, 8, 9, 10, 11, 12, 13}) {
        const auto dist = generar_matriz_lcg(n, SEMILLA_BASE);
        std::size_t mem = 0;
        const auto t0 = clock::now();
        const long long costo = medir_backtracking(n, dist, mem);
        const double dt = std::chrono::duration<double, std::milli>(clock::now() - t0).count();
        std::cout << std::fixed << std::setprecision(4)
                  << "C++,Backtracking," << n << ',' << costo << ',' << dt << ','
                  << std::setprecision(3) << (static_cast<double>(mem) / 1024.0) << ','
                  << std::setprecision(1) << obtener_rss_pico_kb() << '\n';
    }

    for (int n : {4, 6, 8, 10, 12, 14, 15, 16, 17}) {
        const auto dist = generar_matriz_lcg(n, SEMILLA_BASE);
        std::size_t mem = 0;
        const auto t0 = clock::now();
        const long long costo = medir_held_karp(n, dist, mem);
        const double dt = std::chrono::duration<double, std::milli>(clock::now() - t0).count();
        std::cout << std::fixed << std::setprecision(4)
                  << "C++,Held-Karp," << n << ',' << costo << ',' << dt << ','
                  << std::setprecision(3) << (static_cast<double>(mem) / 1024.0) << ','
                  << std::setprecision(1) << obtener_rss_pico_kb() << '\n';
    }

    for (int n : {4, 8, 12, 16, 25, 50, 100, 200, 400}) {
        const auto dist = generar_matriz_lcg(n, SEMILLA_BASE);
        std::size_t mem = 0;
        const int reps = (n <= 50) ? 200 : 20;
        long long costo = 0;
        const auto t0 = clock::now();
        for (int r = 0; r < reps; ++r) {
            costo = medir_vecino_cercano(n, dist, mem);
        }
        const double dt = std::chrono::duration<double, std::milli>(clock::now() - t0).count() / reps;
        std::cout << std::fixed << std::setprecision(6)
                  << "C++,VecinoMasCercano," << n << ',' << costo << ',' << dt << ','
                  << std::setprecision(3) << (static_cast<double>(mem) / 1024.0) << ','
                  << std::setprecision(1) << obtener_rss_pico_kb() << '\n';
    }

    return 0;
}
