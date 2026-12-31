#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static inline uint8_t rotl8(uint8_t x, int r) { r &= 7; return (r == 0) ? x : (uint8_t)((x << r) | (x >> (8 - r))); }
static inline uint8_t rotr8(uint8_t x, int r) { r &= 7; return (r == 0) ? x : (uint8_t)((x >> r) | (x << (8 - r))); }

static uint64_t rng_state;
static inline uint64_t splitmix64(void) {
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static uint8_t AES_SBOX[256], RC_L[8][64], RC_R[8][64], RHO_L[64], RHO_R[64];
static int8_t H8[8][8];

static uint8_t gf_mul(uint8_t a, uint8_t b) {
    uint8_t p = 0;
    for (int i = 0; i < 8; i++) {
        if (b & 1) p ^= a;
        int hi = a & 0x80; a <<= 1; if (hi) a ^= 0x1b;
        b >>= 1;
    }
    return p;
}

static void init_ht(void) {
    for (int x = 0; x < 256; x++) {
        uint8_t inv = 0;
        if (x != 0) {
            uint8_t base = (uint8_t)x, res = 1;
            for (int e = 254; e > 0; e >>= 1) {
                if (e & 1) res = gf_mul(res, base);
                base = gf_mul(base, base);
            }
            inv = res;
        }
        AES_SBOX[x] = (uint8_t)(inv ^ rotl8(inv, 1) ^ rotl8(inv, 2) ^ rotl8(inv, 3) ^ rotl8(inv, 4) ^ 0x63u);
    }
    uint64_t seed = 0x243F6A8885A308D3ULL;
    for (int r = 0; r < 8; r++) {
        for (int i = 0; i < 64; i += 8) {
            seed += 0x9e3779b97f4a7c15ULL; uint64_t z = seed;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL; z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL; z ^= (z >> 31);
            for (int k = 0; k < 8; k++) RC_L[r][i + k] = (uint8_t)(z >> (8 * k));
        }
        for (int i = 0; i < 64; i += 8) {
            seed += 0x9e3779b97f4a7c15ULL; uint64_t z = seed;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL; z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL; z ^= (z >> 31);
            for (int k = 0; k < 8; k++) RC_R[r][i + k] = (uint8_t)(z >> (8 * k));
        }
    }
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++) {
            RHO_L[i * 8 + j] = (uint8_t)(((i + j) % 7) + 1);
            RHO_R[i * 8 + j] = (uint8_t)(((3 * i + 5 * j) % 7) + 1);
            H8[i][j] = (__builtin_popcount(i & j) & 1) ? -1 : 1;
        }
}

static void ht_fwd(uint8_t L[64], uint8_t R[64], int rounds) {
    uint8_t U[64], T[64];
    for (int r = 0; r < rounds; r++) {
        for (int i = 0; i < 64; i++) U[i] = AES_SBOX[R[i] ^ RC_L[r][i]];
        for (int i = 0; i < 8; i++)
            for (int j = 0; j < 8; j++) {
                int acc = 0;
                for (int k = 0; k < 8; k++) acc += H8[i][k] * (int)U[k * 8 + j];
                T[i * 8 + j] = (uint8_t)(acc & 0xff);
            }
        for (int i = 0; i < 64; i++) L[i] = (uint8_t)(L[i] + rotl8(T[i], RHO_L[i]));
        for (int i = 0; i < 64; i++) U[i] = AES_SBOX[L[i] ^ RC_R[r][i]];
        for (int i = 0; i < 8; i++)
            for (int j = 0; j < 8; j++) {
                int acc = 0;
                for (int k = 0; k < 8; k++) acc += (int)U[i * 8 + k] * H8[k][j];
                T[i * 8 + j] = (uint8_t)(acc & 0xff);
            }
        for (int i = 0; i < 64; i++) R[i] = (uint8_t)(R[i] + rotl8(T[i], RHO_R[i]));
    }
}

int main(int argc, char **argv) {
    int shard = (argc > 1) ? atoi(argv[1]) : 0;
    int total = (argc > 2) ? atoi(argv[2]) : 1;
    long scale = (argc > 3) ? atol(argv[3]) : 1;
    long N = 2000000L * scale;
    init_ht();
    rng_state = 0xabcdef0123456789ULL ^ ((uint64_t)shard * 0x9e3779b97f4a7c15ULL);
    printf("HadTile-1024-AES v1 | shard=%d/%d | N=%ld pairs | L_c7(r0,r7) parity leak\n", shard, total, N);
    for (int R = 5; R <= 7; R++) {
        long eq = 0;
        for (long t = 0; t < N; t++) {
            uint8_t L1[64], R1[64], L2[64], R2[64];
            for (int i = 0; i < 64; i += 8) {
                uint64_t a = splitmix64(), b = splitmix64();
                memcpy(L1 + i, &a, 8); memcpy(R1 + i, &b, 8);
            }
            memcpy(L2, L1, 64); memcpy(R2, R1, 64);
            L2[0] ^= 0x01;
            ht_fwd(L1, R1, R); ht_fwd(L2, R2, R);
            uint8_t b0 = (uint8_t)(rotr8((uint8_t)(L2[7] - L1[7]), RHO_L[7]) & 1u);
            uint8_t b7 = (uint8_t)(rotr8((uint8_t)(L2[63] - L1[63]), RHO_L[63]) & 1u);
            if (b0 == b7) eq++;
        }
        double z = ((double)eq - 0.5 * N) / sqrt(0.25 * (double)N);
        printf("  R%d: hits=%ld/%ld | bias=%+.6f | z=%+.2f\n", R, eq, N, (double)eq / N - 0.5, z);
    }
    return 0;
}
