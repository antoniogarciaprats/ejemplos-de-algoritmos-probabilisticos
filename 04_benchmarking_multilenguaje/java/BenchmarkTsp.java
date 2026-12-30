import java.util.Arrays;
import java.util.Locale;

/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 4: Instrumentación de rendimiento en Java 17+ (System.nanoTime + Runtime)
 *              con calentamiento previo de la JVM (warm-up JIT).
 *
 * Salida CSV en stdout:
 *   lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb
 *
 * Compilación y ejecución:
 *   javac BenchmarkTsp.java
 *   java BenchmarkTsp > resultados_java.csv
 *
 * Nota: la columna rss_pico_kb registra la memoria heap usada en JVM como aproximación
 *       indicativa, ya que el recolector de basura (GC) actúa de forma no determinista.
 */
public class BenchmarkTsp {

    private static final int INF = 1_000_000_000;
    private static final long SEMILLA_BASE = 42L;

    private static int[] generarMatrizLcg(int n, long semilla) {
        int[] m = new int[n * n];
        long estado = semilla & 0x7FFFFFFFL;
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                estado = (estado * 1103515245L + 12345L) & 0x7FFFFFFFL;
                int w = 10 + (int) (estado % 90L);
                m[i * n + j] = w;
                m[j * n + i] = w;
            }
        }
        return m;
    }

    private static double heapUsadoKb() {
        Runtime rt = Runtime.getRuntime();
        return (rt.totalMemory() - rt.freeMemory()) / 1024.0;
    }

    /* --- Backtracking --- */
    private static long mejorBt;
    private static boolean encontradoBt;

    private static void btRec(int n, int[] dist, boolean[] vis, int nivel, int actual, long costo) {
        if (nivel == n) {
            int ret = dist[actual * n];
            if (ret < INF && costo + ret < mejorBt) {
                mejorBt = costo + ret;
                encontradoBt = true;
            }
            return;
        }
        int base = actual * n;
        for (int sig = 1; sig < n; sig++) {
            if (vis[sig]) continue;
            int w = dist[base + sig];
            if (w >= INF) continue;
            long nc = costo + w;
            if (encontradoBt && nc >= mejorBt) continue;
            vis[sig] = true;
            btRec(n, dist, vis, nivel + 1, sig, nc);
            vis[sig] = false;
        }
    }

    private static long[] medirBacktracking(int n, int[] dist) {
        boolean[] vis = new boolean[n];
        vis[0] = true;
        mejorBt = Long.MAX_VALUE;
        encontradoBt = false;
        btRec(n, dist, vis, 1, 0, 0L);
        long memBytes = n; // boolean[n] aproximado (1 byte/elemento en HotSpot)
        return new long[] { encontradoBt ? mejorBt : -1L, memBytes };
    }

    /* --- Held-Karp --- */
    private static long[] medirHeldKarp(int n, int[] dist) {
        int numMasks = 1 << n;
        int total = numMasks * n;
        long dpInf = Long.MAX_VALUE / 4;
        long[] dp = new long[total];
        Arrays.fill(dp, dpInf);
        dp[n] = 0L;

        for (int mask = 1; mask < numMasks; mask++) {
            if ((mask & 1) == 0) continue;
            int base = mask * n;
            for (int u = 0; u < n; u++) {
                if ((mask & (1 << u)) == 0) continue;
                long cu = dp[base + u];
                if (cu >= dpInf) continue;
                int row = u * n;
                for (int v = 1; v < n; v++) {
                    if ((mask & (1 << v)) != 0) continue;
                    int w = dist[row + v];
                    if (w >= INF) continue;
                    int idx = (mask | (1 << v)) * n + v;
                    if (cu + w < dp[idx]) dp[idx] = cu + w;
                }
            }
        }

        int full = numMasks - 1;
        long mejor = dpInf;
        for (int u = 1; u < n; u++) {
            long cu = dp[full * n + u];
            int ret = dist[u * n];
            if (cu < dpInf && ret < INF && cu + ret < mejor) mejor = cu + ret;
        }
        long memBytes = (long) total * 8L; // long[total]
        return new long[] { (mejor < dpInf) ? mejor : -1L, memBytes };
    }

    /* --- Vecino Más Cercano --- */
    private static long[] medirVecinoCercano(int n, int[] dist) {
        boolean[] vis = new boolean[n];
        int actual = 0;
        vis[0] = true;
        long costo = 0L;

        for (int paso = 1; paso < n; paso++) {
            int mejorV = -1;
            int mejorD = INF;
            int base = actual * n;
            for (int v = 0; v < n; v++) {
                if (!vis[v] && dist[base + v] < mejorD) {
                    mejorD = dist[base + v];
                    mejorV = v;
                }
            }
            if (mejorV == -1) return new long[] { -1L, n };
            vis[mejorV] = true;
            costo += mejorD;
            actual = mejorV;
        }
        int ret = dist[actual * n];
        return new long[] { (ret < INF) ? costo + ret : -1L, n };
    }

    public static void main(String[] args) {
        Locale.setDefault(Locale.US);

        // Fase de calentamiento (warm-up) para activar optimizaciones JIT antes de medir
        int[] dWarm = generarMatrizLcg(10, SEMILLA_BASE);
        for (int w = 0; w < 3; w++) {
            medirBacktracking(10, dWarm);
            medirHeldKarp(10, dWarm);
            medirVecinoCercano(10, dWarm);
        }

        System.out.println("lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb");

        int[] nsBt = {4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
        for (int n : nsBt) {
            int[] dist = generarMatrizLcg(n, SEMILLA_BASE);
            long t0 = System.nanoTime();
            long[] res = medirBacktracking(n, dist);
            double dt = (System.nanoTime() - t0) / 1e6;
            System.out.printf("Java,Backtracking,%d,%d,%.4f,%.3f,%.1f%n",
                    n, res[0], dt, res[1] / 1024.0, heapUsadoKb());
        }

        int[] nsHk = {4, 6, 8, 10, 12, 14, 15, 16, 17};
        for (int n : nsHk) {
            int[] dist = generarMatrizLcg(n, SEMILLA_BASE);
            long t0 = System.nanoTime();
            long[] res = medirHeldKarp(n, dist);
            double dt = (System.nanoTime() - t0) / 1e6;
            System.out.printf("Java,Held-Karp,%d,%d,%.4f,%.3f,%.1f%n",
                    n, res[0], dt, res[1] / 1024.0, heapUsadoKb());
        }

        int[] nsNn = {4, 8, 12, 16, 25, 50, 100, 200, 400};
        for (int n : nsNn) {
            int[] dist = generarMatrizLcg(n, SEMILLA_BASE);
            int reps = (n <= 50) ? 200 : 20;
            long[] res = new long[] { -1L, 0L };
            long t0 = System.nanoTime();
            for (int r = 0; r < reps; r++) {
                res = medirVecinoCercano(n, dist);
            }
            double dt = ((System.nanoTime() - t0) / 1e6) / reps;
            System.out.printf("Java,VecinoMasCercano,%d,%d,%.6f,%.3f,%.1f%n",
                    n, res[0], dt, res[1] / 1024.0, heapUsadoKb());
        }
    }
}
