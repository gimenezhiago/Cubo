#include "vns.h"

int main(int argc, char **argv) {
    /* Uso: ./TesteCuboVNS <n_embaralha> [seed] */
    int n; unsigned seed;
    if(!ler_args(argc, argv, n, seed, nullptr)) return 1;
    Cubo cubo; cubo_init(cubo); embaralhar(cubo, n, seed);

    std::atomic<bool> achou(false);
    Resultado r = cadeia_vns(cubo, n, seed, 0, MAX_AVAL, achou);

    imprimir("VNS", 1, n, r.f, r.it);
    return 0;
}
/* Compilar: g++ -O3 -o TesteCuboVNS TesteCuboVNS.cpp */