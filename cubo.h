#pragma once
/* Código comum aos quatro binários: cubo, movimentos, fitness e operadores. */
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#define U 0
#define D 1
#define F 2
#define B 3
#define R 4
#define L 5
#define NUM_MOV       18
#define FIT_MAX       100.0f
#define MAX_CROM_MULT 2
#ifndef MAX_AVAL
#define MAX_AVAL      10000000LL   /* orçamento de avaliações, igual para GA e VNS */
#endif

/* Menor soma = melhor. Ordem: correto, orientado, permutado, incorreto */
static const int FC[4] = {-10, -3, -2, 0};
static const int FB[4] = {-10, -3, -2, 0};

/* Coordenadas físicas das 12 bordas e seus centros esperados (face, lin, col) */
static const int BORDAS[12][2][3] = {
    {{U,2,1},{F,0,1}}, {{U,1,2},{R,0,1}}, {{U,0,1},{B,0,1}}, {{U,1,0},{L,0,1}},
    {{F,1,2},{R,1,0}}, {{F,1,0},{L,1,2}}, {{B,1,0},{R,1,2}}, {{B,1,2},{L,1,0}},
    {{D,0,1},{F,2,1}}, {{D,1,2},{R,2,1}}, {{D,2,1},{B,2,1}}, {{D,1,0},{L,2,1}}
};
static const int BCOR[12][2] = {
    {U,F},{U,R},{U,B},{U,L},{F,R},{F,L},{B,R},{B,L},{D,F},{D,R},{D,B},{D,L}
};

/* Coordenadas físicas dos 8 cantos e seus centros esperados */
static const int CANTOS[8][3][3] = {
    {{U,2,2},{F,0,2},{R,0,0}}, {{U,2,0},{F,0,0},{L,0,2}},
    {{U,0,2},{B,0,0},{R,0,2}}, {{U,0,0},{B,0,2},{L,0,0}},
    {{D,0,2},{F,2,2},{R,2,0}}, {{D,0,0},{F,2,0},{L,2,2}},
    {{D,2,2},{B,2,0},{R,2,2}}, {{D,2,0},{B,2,2},{L,2,0}}
};
static const int CCOR[8][3] = {
    {U,F,R},{U,F,L},{U,B,R},{U,B,L},{D,F,R},{D,F,L},{D,B,R},{D,B,L}
};

struct Cubo { int face[6][3][3]; };

void cubo_init(Cubo &c) {
    for(int f=0;f<6;f++) for(int i=0;i<3;i++) for(int j=0;j<3;j++) c.face[f][i][j]=f;
}
bool resolvido(const Cubo &c) {
    for(int f=0;f<6;f++) for(int i=0;i<3;i++) for(int j=0;j<3;j++) if(c.face[f][i][j]!=f) return false;
    return true;
}
static void rot(Cubo&c,int f,int cw){int t[3][3];for(int i=0;i<3;i++)for(int j=0;j<3;j++)t[i][j]=c.face[f][i][j];if(cw){for(int i=0;i<3;i++)for(int j=0;j<3;j++)c.face[f][j][2-i]=t[i][j];}else{for(int i=0;i<3;i++)for(int j=0;j<3;j++)c.face[f][2-j][i]=t[i][j];}}
static void mU(Cubo&c){rot(c,U,1);int t[3];for(int j=0;j<3;j++)t[j]=c.face[F][0][j];for(int j=0;j<3;j++)c.face[F][0][j]=c.face[R][0][j];for(int j=0;j<3;j++)c.face[R][0][j]=c.face[B][0][j];for(int j=0;j<3;j++)c.face[B][0][j]=c.face[L][0][j];for(int j=0;j<3;j++)c.face[L][0][j]=t[j];}
static void mD(Cubo&c){rot(c,D,1);int t[3];for(int j=0;j<3;j++)t[j]=c.face[F][2][j];for(int j=0;j<3;j++)c.face[F][2][j]=c.face[L][2][j];for(int j=0;j<3;j++)c.face[L][2][j]=c.face[B][2][j];for(int j=0;j<3;j++)c.face[B][2][j]=c.face[R][2][j];for(int j=0;j<3;j++)c.face[R][2][j]=t[j];}
static void mF(Cubo&c){rot(c,F,1);int t[3];for(int j=0;j<3;j++)t[j]=c.face[U][2][j];for(int j=0;j<3;j++)c.face[U][2][j]=c.face[L][2-j][2];for(int j=0;j<3;j++)c.face[L][j][2]=c.face[D][0][j];for(int j=0;j<3;j++)c.face[D][0][j]=c.face[R][2-j][0];for(int j=0;j<3;j++)c.face[R][j][0]=t[j];}
static void mB(Cubo&c){rot(c,B,1);int t[3];for(int j=0;j<3;j++)t[j]=c.face[U][0][j];for(int j=0;j<3;j++)c.face[U][0][j]=c.face[R][j][2];for(int j=0;j<3;j++)c.face[R][j][2]=c.face[D][2][2-j];for(int j=0;j<3;j++)c.face[D][2][j]=c.face[L][2-j][0];for(int j=0;j<3;j++)c.face[L][j][0]=t[2-j];}
static void mR(Cubo&c){rot(c,R,1);int t[3];for(int i=0;i<3;i++)t[i]=c.face[U][i][2];for(int i=0;i<3;i++)c.face[U][i][2]=c.face[F][i][2];for(int i=0;i<3;i++)c.face[F][i][2]=c.face[D][i][2];for(int i=0;i<3;i++)c.face[D][i][2]=c.face[B][2-i][0];for(int i=0;i<3;i++)c.face[B][2-i][0]=t[i];}
static void mL(Cubo&c){rot(c,L,1);int t[3];for(int i=0;i<3;i++)t[i]=c.face[U][i][0];for(int i=0;i<3;i++)c.face[U][i][0]=c.face[B][2-i][2];for(int i=0;i<3;i++)c.face[B][2-i][2]=c.face[D][i][0];for(int i=0;i<3;i++)c.face[D][i][0]=c.face[F][i][0];for(int i=0;i<3;i++)c.face[F][i][0]=t[i];}

void aplicar_mov(Cubo&c,int m){void(*tab[6])(Cubo&)={mU,mD,mF,mB,mR,mL};int b=m%6,tp=m/6;if(tp==0)tab[b](c);else if(tp==1){tab[b](c);tab[b](c);tab[b](c);}else{tab[b](c);tab[b](c);}}
void aplicar(Cubo&c,const std::vector<int>&v){for(int m:v)aplicar_mov(c,m);}

/* -----------------------------------------------------------------------
 * Estado de borda i  →  0=correto  1=orientado  2=permutado  3=incorreto
 * ----------------------------------------------------------------------- */
static int eb(const Cubo &c, int i) {
    int c0 = c.face[BORDAS[i][0][0]][BORDAS[i][0][1]][BORDAS[i][0][2]];
    int c1 = c.face[BORDAS[i][1][0]][BORDAS[i][1][1]][BORDAS[i][1][2]];
    int e0 = BCOR[i][0], e1 = BCOR[i][1];
    if(c0==e0 && c1==e1) return 0;
    if(c0==e1 && c1==e0) return 2;
    if(c0==e0 || c1==e1) return 1;
    return 3;
}

/* -----------------------------------------------------------------------
 * Estado de canto i  →  0=correto  1=orientado  2=permutado  3=incorreto
 * ----------------------------------------------------------------------- */
static int ec(const Cubo &c, int i) {
    int co[3], es[3];
    for(int k=0;k<3;k++){
        co[k] = c.face[CANTOS[i][k][0]][CANTOS[i][k][1]][CANTOS[i][k][2]];
        es[k] = CCOR[i][k];
    }
    int ct=0;
    for(int k=0;k<3;k++) if(co[k]==es[k]) ct++;
    if(ct==3) return 0;
    int tm=0;
    for(int k=0;k<3;k++) for(int m=0;m<3;m++) if(co[k]==es[m]){tm++;break;}
    if(tm==3 && ct==0) return 2;
    if(ct==1)          return 1;
    return 3;
}

static float fitness(const Cubo &orig, const std::vector<int> &v) {
    Cubo c = orig;
    aplicar(c, v);
    if(resolvido(c)) return FIT_MAX;
    int s = 0;
    for(int i=0;i<12;i++) s += FB[eb(c,i)];
    for(int i=0;i<8;i++)  s += FC[ec(c,i)];
    /* soma vai de -200 (todas as peças corretas) a 0 */
    return std::min(99.0f, -s * 0.5f);
}

typedef std::vector<int> Sol;

static Sol solucao_aleatoria(int n, std::mt19937 &rng) {
    Sol v(n + (int)(rng() % (n + 1)));          /* tamanho entre n e 2n */
    for(auto &m : v) m = rng() % NUM_MOV;
    return v;
}

/* Operadores comuns (mutação do GA e vizinhanças N1..N3 do VNS):
 * 1 = trocar, 2 = adicionar, 3 = remover */
static void perturbar(Sol &x, int op, int max_crom, std::mt19937 &rng) {
    int n = (int)x.size();
    if(op == 2 && n < max_crom) {
        int pos = rng() % (n + 1);
        x.insert(x.begin() + pos, rng() % NUM_MOV);
    } else if(op == 3 && n > 1) {
        x.erase(x.begin() + rng() % n);
    } else {
        x[rng() % n] = rng() % NUM_MOV;
    }
}

/* Sem repetir a face anterior e sem sequências como U D U */
static void embaralhar(Cubo &c, int n, unsigned seed) {
    std::mt19937 r(seed);
    static const char *nm[NUM_MOV] = {
        "U","D","F","B","R","L","U'","D'","F'","B'","R'","L'","U2","D2","F2","B2","R2","L2"
    };
    int f1 = -1, f2 = -1;   /* última e penúltima faces */
    fprintf(stderr, "Embaralhamento (%d mov): ", n);
    for(int i=0;i<n;) {
        int m = r() % NUM_MOV, f = m % 6;
        if(f == f1) continue;
        if(f == f2 && f/2 == f1/2) continue;
        aplicar_mov(c, m);
        fprintf(stderr, "%s ", nm[m]);
        f2 = f1; f1 = f; i++;
    }
    fprintf(stderr, "\n");
}

static int ler_args(int argc, char **argv, int &n, unsigned &seed, unsigned *threads) {
    n = argc > 1 ? atoi(argv[1]) : 20;
    int i = 2;
    if(threads) { *threads = argc > i ? (unsigned)atoi(argv[i]) : 4; i++; if(*threads < 1) *threads = 1; }
    seed = argc > i ? (unsigned)atoi(argv[i]) : 42;
    if(n < 1 || n > 30) { fprintf(stderr, "ERRO: n_embaralha deve ser entre 1 e 30\n"); return 0; }
    return 1;
}

static void imprimir(const char *nome, unsigned threads, int n, float f, int it) {
    printf("RESULTADO,%s,%u,%d,%.4f,%s,%d\n", nome, threads, n, f, f >= FIT_MAX ? "SIM" : "NAO", it);
}