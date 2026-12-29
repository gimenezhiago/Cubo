#include <tbb/global_control.h>
#include <tbb/parallel_for.h>
#include "vns.h"

int main(int argc, char **argv) {
    /* Uso: ./TesteCuboVNSParalelo <n_embaralha> <n_threads> [seed] */
    int n; unsigned seed, nt;
    if(!ler_args(argc, argv, n, seed, &nt)) return 1;
    tbb::global_control gc(tbb::global_control::max_allowed_parallelism, nt);
    Cubo cubo; cubo_init(cubo); embaralhar(cubo, n, seed);

    /* uma cadeia independente por thread; o orçamento total é dividido */
    std::atomic<bool> achou(false);
    std::vector<Resultado> res(nt);
    tbb::parallel_for(0u, nt, [&](unsigned id) {
        res[id] = cadeia_vns(cubo, n, seed, id, MAX_AVAL / nt, achou);
    }, tbb::simple_partitioner());

    Resultado r = *std::max_element(res.begin(), res.end(),
        [](const Resultado &a, const Resultado &b){ return a.f < b.f; });

    imprimir("VNSParalelo", nt, n, r.f, r.it);
    return 0;
}
/* Compilar: g++ -O3 -o TesteCuboVNSParalelo TesteCuboVNSParalelo.cpp -ltbb */