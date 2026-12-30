import java.util.Arrays;

/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 2: Algoritmo de Held-Karp (Programación Dinámica con bitmasks)
 *              con reconstrucción de la ruta óptima.
 *
 * Complejidad temporal teórica:  O(n^2 * 2^n)
 * Complejidad espacial teórica:  O(n * 2^n)
 *
 * Compilación y ejecución (JDK 17+):
 *   javac TspHeldKarp.java
 *   java TspHeldKarp
 */
public class TspHeldKarp {

    public static final int INF = 1_000_000_000;
    private static final long DP_INF = Long.MAX_VALUE / 4;

    public static final class Resultado {
        public boolean encontrado = false;
        public long mejorCosto = DP_INF;
        public int[] mejorRuta;
        public long estadosDp;
        public long memoriaTablasBytes;
    }

    public static Resultado resolver(int[][] dist) {
        Resultado res = new Resultado();
        int n = dist.length;
        if (n <= 0 || n > 20) {
            return res;
        }

        int numMasks = 1 << n;
        int totalCeldas = numMasks * n;
        long[] dp = new long[totalCeldas];
        int[] padre = new int[totalCeldas];
        Arrays.fill(dp, DP_INF);
        Arrays.fill(padre, -1);

        dp[1 * n] = 0L; // mask = {0}, último nodo = 0

        for (int mask = 1; mask < numMasks; mask++) {
            if ((mask & 1) == 0) {
                continue;
            }
            int base = mask * n;
            for (int u = 0; u < n; u++) {
                if ((mask & (1 << u)) == 0) {
                    continue;
                }
                long costoU = dp[base + u];
                if (costoU >= DP_INF) {
                    continue;
                }
                for (int v = 1; v < n; v++) {
                    if ((mask & (1 << v)) != 0) {
                        continue;
                    }
                    int arista = dist[u][v];
                    if (arista >= INF) {
                        continue;
                    }
                    int nextMask = mask | (1 << v);
                    int idxNext = nextMask * n + v;
                    long candidato = costoU + arista;
                    if (candidato < dp[idxNext]) {
                        dp[idxNext] = candidato;
                        padre[idxNext] = u;
                    }
                }
            }
        }

        int fullMask = numMasks - 1;
        long mejor = DP_INF;
        int ultimo = -1;
        for (int u = 1; u < n; u++) {
            long costoU = dp[fullMask * n + u];
            int retorno = dist[u][0];
            if (costoU < DP_INF && retorno < INF) {
                long total = costoU + retorno;
                if (total < mejor) {
                    mejor = total;
                    ultimo = u;
                }
            }
        }

        res.estadosDp = totalCeldas;
        // long (8 bytes) + int (4 bytes) por cada estado DP
        res.memoriaTablasBytes = (long) totalCeldas * (8L + 4L);

        if (ultimo == -1) {
            return res;
        }

        res.encontrado = true;
        res.mejorCosto = mejor;
        res.mejorRuta = new int[n];
        int maskActual = fullMask;
        int nodo = ultimo;
        for (int pos = n - 1; pos >= 1; pos--) {
            res.mejorRuta[pos] = nodo;
            int prev = padre[maskActual * n + nodo];
            maskActual ^= (1 << nodo);
            nodo = prev;
        }
        return res;
    }

    public static int[][] generarMatrizLcg(int n, long semilla) {
        int[][] matriz = new int[n][n];
        long estado = semilla & 0x7FFFFFFFL;
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                estado = (estado * 1103515245L + 12345L) & 0x7FFFFFFFL;
                int w = 10 + (int) (estado % 90L);
                matriz[i][j] = w;
                matriz[j][i] = w;
            }
        }
        return matriz;
    }

    private static void mostrar(String titulo, int[][] matriz, String[] nombres) {
        Resultado res = resolver(matriz);
        System.out.printf("=== %s (n = %d) ===%n", titulo, matriz.length);
        if (!res.encontrado) {
            System.out.println("No existe un ciclo hamiltoniano factible.\n");
            return;
        }

        System.out.println("Costo minimo optimo: " + res.mejorCosto);
        StringBuilder sb = new StringBuilder("Ruta optima: ");
        boolean conNombres = (nombres != null && nombres.length == matriz.length);
        for (int nodo : res.mejorRuta) {
            sb.append(nodo);
            if (conNombres) {
                sb.append(" (").append(nombres[nodo]).append(")");
            }
            sb.append(" -> ");
        }
        sb.append("0");
        if (conNombres) {
            sb.append(" (").append(nombres[0]).append(")");
        }
        System.out.println(sb);
        System.out.printf("Estados DP (n * 2^n): %d | Memoria tablas DP: %.2f KB%n%n",
                res.estadosDp, res.memoriaTablasBytes / 1024.0);
    }

    public static void main(String[] args) {
        String[] nombres = {
            "Almacen Central",
            "Poligono Norte",
            "Puerto Logistico",
            "Centro Urbano",
            "Parque Tecnologico",
            "Estacion Sur"
        };
        int[][] matrizFija = {
            {  0,  18,  32,  25,  40,  29 },
            { 18,   0,  21,  34, INF,  37 },
            { 32,  21,   0,  16,  28,  23 },
            { 25,  34,  16,   0,  19,  31 },
            { 40, INF,  28,  19,   0,  15 },
            { 29,  37,  23,  31,  15,   0 }
        };
        mostrar("Red Logistica con Restriccion (1 <-> 4 bloqueada)", matrizFija, nombres);
        mostrar("Instancia Determinista LCG (semilla = 42, n = 10)", generarMatrizLcg(10, 42L), null);
        mostrar("Instancia Determinista LCG (semilla = 42, n = 15)", generarMatrizLcg(15, 42L), null);
    }
}
