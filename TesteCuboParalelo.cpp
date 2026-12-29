#include <tbb/global_control.h>
#include <tbb/parallel_for.h>
#include "cubo.h"

#define TAM_POP       30000
#define TAM_BLOCO     500
#define TAX_MUT_INI   0.02f
#define TAX_MUT_INC   0.005f
#define ELITE_FRAC    0.05f
#define REINIT_FRAC   0.30f

struct Ind { Sol v; float f = 0; };

static bool melhor(const Ind &a, const Ind &b) { return a.f > b.f; }

/* Torneio de 4: devolve os dois melhores */
static void torneio(const std::vector<Ind> &pop, int &a, int &b, std::mt19937 &rng) {
    int c[4];
    for(int i=0;i<4;i++) c[i] = rng() % TAM_POP;
    std::sort(c, c+4, [&](int x, int y){ return pop[x].f > pop[y].f; });
    a = c[0]; b = c[1];
}

/* Cruzamento de um ponto em cada pai (preserva trechos de movimentos) */
static Ind cruzar(const Ind &p1, const Ind &p2, std::mt19937 &rng) {
    size_t i = rng() % (p1.v.size() + 1), j = rng() % (p2.v.size() + 1);
    Ind f; f.v.assign(p1.v.begin(), p1.v.begin() + i);
    f.v.insert(f.v.end(), p2.v.begin() + j, p2.v.end());
    if(f.v.empty()) f.v = p1.v;
    return f;
}

/* Aplica fn(i, rng) em [ini, fim). A semente depende só do bloco e da
 * geração, então o resultado não muda com o número de threads. */
template <class Fn>
static void por_blocos(int ini, int fim, unsigned seed, int g, Fn fn) {
    int nb = (fim - ini + TAM_BLOCO - 1) / TAM_BLOCO;
    auto bloco = [&](int b) {
        std::seed_seq sq{seed, (unsigned)g, (unsigned)b, (unsigned)ini};
        std::mt19937 rng(sq);
        int i0 = ini + b * TAM_BLOCO, i1 = std::min(fim, i0 + TAM_BLOCO);
        for(int i=i0;i<i1;i++) fn(i, rng);
    };
    tbb::parallel_for(0, nb, bloco);
}

int main(int argc, char **argv) {
    /* Uso: ./TesteCuboParalelo <n_embaralha> <n_threads> [seed] */
    int n; unsigned seed, nt;
    if(!ler_args(argc, argv, n, seed, &nt)) return 1;
    tbb::global_control gc(tbb::global_control::max_allowed_parallelism, nt);

    Cubo cubo; cubo_init(cubo); embaralhar(cubo, n, seed);

    const int max_crom = n * MAX_CROM_MULT;
    const int n_elite  = (int)(TAM_POP * ELITE_FRAC);
    const int n_reinit = (int)(TAM_POP * REINIT_FRAC);

    auto novo = [&](Ind &ind, std::mt19937 &rng) {
        ind.v = solucao_aleatoria(n, rng);
        ind.f = fitness(cubo, ind.v);
    };

    std::vector<Ind> pop(TAM_POP), filhos(TAM_POP);
    por_blocos(0, TAM_POP, seed, 0, [&](int i, std::mt19937 &rng){ novo(pop[i], rng); });
    std::stable_sort(pop.begin(), pop.end(), melhor);

    long long aval = TAM_POP;
    float taxa = TAX_MUT_INI, mg = pop[0].f;
    int estag = 0, g = 0;

    /* para ao resolver ou ao esgotar o orçamento de avaliações */
    while(pop[0].f < FIT_MAX && aval < MAX_AVAL) {
        g++;
        std::copy(pop.begin(), pop.begin() + n_elite, filhos.begin());
        por_blocos(n_elite, TAM_POP, seed, g, [&](int i, std::mt19937 &rng){
            int a, b; torneio(pop, a, b, rng);
            Ind f = cruzar(pop[a], pop[b], rng);
            if((int)f.v.size() > max_crom) f.v.resize(max_crom);
            if((rng() % 10000) / 10000.f < taxa) perturbar(f.v, 1 + rng() % 3, max_crom, rng);
            f.f = fitness(cubo, f.v);
            filhos[i] = std::move(f);
        });
        aval += TAM_POP - n_elite;
        pop.swap(filhos);
        std::stable_sort(pop.begin(), pop.end(), melhor);

        if(pop[0].f > mg) { mg = pop[0].f; estag = 0; taxa = TAX_MUT_INI; continue; }
        estag++;
        taxa += TAX_MUT_INC;
        if(estag % 20 == 0 && pop[0].f < FIT_MAX) {
            /* reinicializa parte da população, preservando a elite */
            por_blocos(n_elite, n_elite + n_reinit, seed, g, [&](int i, std::mt19937 &rng){ novo(pop[i], rng); });
            aval += n_reinit;
            taxa = TAX_MUT_INI;
            std::stable_sort(pop.begin(), pop.end(), melhor);
        }
    }

    imprimir("Paralelo", nt, n, pop[0].f, g);
    return 0;
}
/* Compilar: g++ -O3 -o TesteCuboParalelo TesteCuboParalelo.cpp -ltbb */