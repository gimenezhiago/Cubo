#pragma once
/* Uma cadeia de VNS, usada pela versão sequencial e pela paralela. */
#include <atomic>
#include <numeric>
#include "cubo.h"

#define KMAX          3     /* trocar, adicionar, remover */
#define LS_MAX_PASSES 5

struct Resultado { float f = -1; int it = 0; };

/* Busca local: fixa o melhor dos 18 movimentos em cada posição */
static void busca_local(Sol &x, float &fx, const Cubo &cubo, std::mt19937 &rng, long long &aval) {
    for(int p=0;p<LS_MAX_PASSES && fx < FIT_MAX;p++) {
        bool melhorou = false;
        std::vector<int> ordem(x.size());
        std::iota(ordem.begin(), ordem.end(), 0);
        std::shuffle(ordem.begin(), ordem.end(), rng);
        for(int pos : ordem) {
            int escolhido = x[pos], original = x[pos];
            for(int m=0;m<NUM_MOV;m++) {
                if(m == original) continue;
                x[pos] = m;
                float f = fitness(cubo, x);
                aval++;
                if(f > fx) { fx = f; escolhido = m; melhorou = true; }
            }
            x[pos] = escolhido;
            if(fx >= FIT_MAX) return;
        }
        if(!melhorou) return;
    }
}

static Resultado cadeia_vns(const Cubo &cubo, int n, unsigned seed, unsigned id,
                            long long orcamento, std::atomic<bool> &achou) {
    std::seed_seq sq{seed, id};
    std::mt19937 rng(sq);
    const int max_crom = n * MAX_CROM_MULT;

    Sol x = solucao_aleatoria(n, rng);
    float fx = fitness(cubo, x);
    long long aval = 1;
    Resultado r; r.f = fx;
    int estag = 0;

    while(r.f < FIT_MAX && aval < orcamento && !achou.load(std::memory_order_relaxed)) {
        r.it++;
        for(int k=1; k<=KMAX && fx < FIT_MAX;) {
            Sol xl = x;
            perturbar(xl, k, max_crom, rng);
            float fl = fitness(cubo, xl);
            aval++;
            busca_local(xl, fl, cubo, rng, aval);
            if(fl > fx) { x = std::move(xl); fx = fl; k = 1; }
            else k++;
        }
        if(fx > r.f) { r.f = fx; estag = 0; }
        else if(++estag % 20 == 0) {          /* reinício aleatório */
            x = solucao_aleatoria(n, rng);
            fx = fitness(cubo, x);
            aval++;
        }
    }
    if(r.f >= FIT_MAX) achou.store(true);
    return r;
}