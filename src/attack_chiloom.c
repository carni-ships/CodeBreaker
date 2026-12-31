#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline uint64_t rotl64(uint64_t x, int r) { r &= 63; return (r == 0) ? x : ((x << r) | (x >> (64 - r))); }
static inline uint64_t rotr64(uint64_t x, int r) { r &= 63; return (r == 0) ? x : ((x >> r) | (x << (64 - r))); }

static uint64_t rng_state;
static inline uint64_t splitmix64(void) {
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static const int CL_RHO[10] = {0, 11, 29, 43, 59, 7, 19, 37, 53, 61};
static const int CL_PI[10]  = {0, 6, 2, 8, 4, 5, 1, 7, 3, 9};
static const int CL_SHA[5]  = {13, 23, 31, 47, 57};
static const int CL_SHB[5]  = {5, 17, 29, 39, 51};
static uint64_t CL_RCA[24], CL_RCB[24];

static void init_chiloom(void) {
    uint64_t z = 0x9e3779b97f4a7c15ULL;
    for (int r = 0; r < 24; r++) {
        z += 0x9e3779b97f4a7c15ULL; uint64_t a = z;
        a = (a ^ (a >> 30)) * 0xbf58476d1ce4e5b9ULL; a = (a ^ (a >> 27)) * 0x94d049bb133111ebULL;
        CL_RCA[r] = a ^ (a >> 31);
        z += 0x9e3779b97f4a7c15ULL; uint64_t b = z;
        b = (b ^ (b >> 30)) * 0xbf58476d1ce4e5b9ULL; b = (b ^ (b >> 27)) * 0x94d049bb133111ebULL;
        CL_RCB[r] = b ^ (b >> 31);
    }
}

static void chi5_inv(const uint64_t y[5], uint64_t x[5]) {
    for (int i = 0; i < 5; i++) {
        uint64_t y1 = y[(i + 1) % 5], y2 = y[(i + 2) % 5], y3 = y[(i + 3) % 5], y4 = y[(i + 4) % 5];
        x[i] = y[i] ^ ((~y1) & (y2 ^ ((~y3) & y4)));
    }
}

static void cl_fwd(uint64_t s[10], int r0, int r1) {
    for (int r = r0; r < r1; r++) {
        uint64_t c[5], d[5], t[10];
        for (int i = 0; i < 5; i++) c[i] = s[i] ^ s[5 + i];
        for (int i = 0; i < 5; i++)
            d[i] = c[(i + 4) % 5] ^ rotl64(c[(i + 1) % 5], 1)
                 ^ rotl64(c[(i + 2) % 5], 19) ^ rotl64(c[(i + 3) % 5], 41);
        for (int i = 0; i < 5; i++) { s[i] ^= d[i]; s[5 + i] ^= d[i]; }
        for (int i = 0; i < 5; i++) s[i] ^= rotl64(s[5 + (i + 2) % 5], CL_SHA[i]);
        for (int i = 0; i < 5; i++) s[5 + i] ^= rotl64(s[(i + 3) % 5], CL_SHB[i]);
        for (int j = 0; j < 10; j++) t[CL_PI[j]] = rotl64(s[j], CL_RHO[j]);
        for (int i = 0; i < 5; i++) {
            s[i] = t[i] ^ ((~t[(i + 1) % 5]) & t[(i + 2) % 5]);
            s[5 + i] = t[5 + i] ^ ((~t[5 + (i + 1) % 5]) & t[5 + (i + 2) % 5]);
        }
        s[0] ^= CL_RCA[r]; s[5] ^= CL_RCB[r];
    }
}

static void cl_inv(uint64_t s[10], int r0, int r1) {
    for (int r = r1 - 1; r >= r0; r--) {
        uint64_t t[10], c[5], d[5];
        s[0] ^= CL_RCA[r]; s[5] ^= CL_RCB[r];
        chi5_inv(s, t); chi5_inv(s + 5, t + 5);
        for (int j = 0; j < 10; j++) s[j] = rotr64(t[CL_PI[j]], CL_RHO[j]);
        for (int i = 0; i < 5; i++) s[5 + i] ^= rotl64(s[(i + 3) % 5], CL_SHB[i]);
        for (int i = 0; i < 5; i++) s[i] ^= rotl64(s[5 + (i + 2) % 5], CL_SHA[i]);
        for (int i = 0; i < 5; i++) c[i] = s[i] ^ s[5 + i];
        for (int i = 0; i < 5; i++)
            d[i] = c[(i + 4) % 5] ^ rotl64(c[(i + 1) % 5], 1)
                 ^ rotl64(c[(i + 2) % 5], 19) ^ rotl64(c[(i + 3) % 5], 41);
        for (int i = 0; i < 5; i++) { s[i] ^= d[i]; s[5 + i] ^= d[i]; }
    }
}

int main(int argc, char **argv) {
    int shard = (argc > 1) ? atoi(argv[1]) : 0;
    int total = (argc > 2) ? atoi(argv[2]) : 1;
    init_chiloom();
    rng_state = 0xdeadbeefcafebabeULL ^ ((uint64_t)shard * 0x9e3779b97f4a7c15ULL);
    const int bits[18] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};
    printf("ChiLoom-640 | shard=%d/%d | Paired theta-cancel conditional cubes\n", shard, total);
    int dims[3] = {9, 17, 18};
    int splits[3][2] = {{2, 5}, {2, 6}, {3, 6}};
    for (int ci = 0; ci < 3; ci++) {
        int d = dims[ci], rb = splits[ci][0], rf = splits[ci][1];
        uint64_t base[10];
        for (int i = 0; i < 10; i++) base[i] = splitmix64();
        base[1] = 0; base[6] = 0; base[4] = ~0ULL; base[9] = ~0ULL;
        uint64_t sum_b[10] = {0}, sum_f[10] = {0};
        uint64_t lim = 1ULL << d;
        for (uint64_t m = 0; m < lim; m++) {
            uint64_t v = 0;
            for (int k = 0; k < d; k++) if ((m >> k) & 1ULL) v |= (1ULL << bits[k]);
            uint64_t sb[10], sf[10];
            memcpy(sb, base, sizeof(base));
            sb[0] ^= v; sb[5] ^= v;
            for (int i = 0; i < 5; i++) {
                sf[i] = sb[i] ^ ((~sb[(i + 1) % 5]) & sb[(i + 2) % 5]);
                sf[5 + i] = sb[5 + i] ^ ((~sb[5 + (i + 1) % 5]) & sb[5 + (i + 2) % 5]);
            }
            sf[0] ^= CL_RCA[rb]; sf[5] ^= CL_RCB[rb];
            cl_inv(sb, 0, rb);
            cl_fwd(sf, rb + 1, rb + rf);
            for (int i = 0; i < 10; i++) { sum_b[i] ^= sb[i]; sum_f[i] ^= sf[i]; }
        }
        int zb = 0, zf = 0;
        for (int i = 0; i < 10; i++) {
            zb += 64 - __builtin_popcountll(sum_b[i]);
            zf += 64 - __builtin_popcountll(sum_f[i]);
        }
        printf("  %dR (%dB+%dF) dim=%2d: bwd_zero=%3d/640 | fwd_zero=%3d/640\n",
               rb + rf, rb, rf, d, zb, zf);
    }
    return 0;
}
