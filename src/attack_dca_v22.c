#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static inline uint64_t rotl64(uint64_t x, int r) { return (r == 0) ? x : ((x << r) | (x >> (64 - r))); }
static inline uint64_t rotr64(uint64_t x, int r) { return (r == 0) ? x : ((x >> r) | (x << (64 - r))); }

static uint64_t rng_state;
static inline uint64_t splitmix64(void) {
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static const uint64_t DCA_RC20[20] = {
    0x243f6a8885a308d3ULL, 0x13198a2e03707344ULL, 0xa4093822299f31d0ULL, 0x082efa98ec4e6c89ULL,
    0x452821e638d01377ULL, 0xbe5466cf34e90c6cULL, 0xc0ac29b7c97c50ddULL, 0x3f84d5b5b5470917ULL,
    0x9216d5d98979fb1bULL, 0xd1310ba698dfb5acULL, 0x2ffd72dbd01adfb7ULL, 0xb8e1afed6a267e96ULL,
    0xba7c9045f12c7f99ULL, 0x24a19947b3916cf7ULL, 0x0801f2e2858efc16ULL, 0x636920d871574e69ULL,
    0xa458fea3f4933d7eULL, 0x0d95748f728eb658ULL, 0x718bcd5882154aeeULL, 0x7b54a41dc25a59b5ULL
};

static const int R_ADD[5] = { 11, 23, 31, 47, 59 };
static const int R_MIX[5] = { 17, 30, 43, 56,  3 };

__attribute__((noinline))
static void dca_v22_fwd(uint64_t s[10], int r0, int r1) {
    uint64_t a0 = s[0], a1 = s[1], a2 = s[2], a3 = s[3], a4 = s[4];
    uint64_t b0 = s[5], b1 = s[6], b2 = s[7], b3 = s[8], b4 = s[9];
    for (int r = r0; r < r1; r++) {
        a0 ^= DCA_RC20[r];
        b0 ^= rotl64(DCA_RC20[r] ^ 0x9e3779b97f4a7c15ULL, 32);
        uint64_t c0 = a0 ^ b0, c1 = a1 ^ b1, c2 = a2 ^ b2, c3 = a3 ^ b3, c4 = a4 ^ b4;
        uint64_t d0 = c4 ^ rotl64(c1, 1), d1 = c0 ^ rotl64(c2, 1), d2 = c1 ^ rotl64(c3, 1);
        uint64_t d3 = c2 ^ rotl64(c4, 1), d4 = c3 ^ rotl64(c0, 1);
        a0 ^= d0; a1 ^= d1; a2 ^= d2; a3 ^= d3; a4 ^= d4;
        b0 ^= d0; b1 ^= d1; b2 ^= d2; b3 ^= d3; b4 ^= d4;
        uint64_t ta0 = a0 ^ (~a1 & a2), ta1 = a1 ^ (~a2 & a3), ta2 = a2 ^ (~a3 & a4);
        uint64_t ta3 = a3 ^ (~a4 & a0), ta4 = a4 ^ (~a0 & a1);
        uint64_t tb0 = b0 ^ (~b1 & b2), tb1 = b1 ^ (~b2 & b3), tb2 = b2 ^ (~b3 & b4);
        uint64_t tb3 = b3 ^ (~b4 & b0), tb4 = b4 ^ (~b0 & b1);
        ta0 += rotl64(tb0, 11); tb0 = rotl64(tb0 ^ ta0, 17);
        ta1 += rotl64(tb1, 23); tb1 = rotl64(tb1 ^ ta1, 30);
        ta2 += rotl64(tb2, 31); tb2 = rotl64(tb2 ^ ta2, 43);
        ta3 += rotl64(tb3, 47); tb3 = rotl64(tb3 ^ ta3, 56);
        ta4 += rotl64(tb4, 59); tb4 = rotl64(tb4 ^ ta4,  3);
        a0 = rotl64(ta1, 1);  a1 = rotl64(ta2, 13); a2 = rotl64(ta3, 27);
        a3 = rotl64(ta4, 41); a4 = rotl64(ta0, 59);
        b0 = rotl64(tb2, 7);  b1 = rotl64(tb3, 19); b2 = rotl64(tb4, 31);
        b3 = rotl64(tb0, 47); b4 = rotl64(tb1, 61);
    }
    s[0] = a0; s[1] = a1; s[2] = a2; s[3] = a3; s[4] = a4;
    s[5] = b0; s[6] = b1; s[7] = b2; s[8] = b3; s[9] = b4;
}

static void chi5_inv(const uint64_t y[5], uint64_t x[5]) {
    for (int i = 0; i < 5; i++) {
        uint64_t y1 = y[(i + 1) % 5], y2 = y[(i + 2) % 5], y3 = y[(i + 3) % 5], y4 = y[(i + 4) % 5];
        x[i] = y[i] ^ ((~y1) & (y2 ^ ((~y3) & y4)));
    }
}

static void dca_v22_inv(uint64_t s[10], int r0, int r1) {
    for (int r = r1 - 1; r >= r0; r--) {
        uint64_t ta[5], tb[5];
        ta[1] = rotr64(s[0], 1);  ta[2] = rotr64(s[1], 13); ta[3] = rotr64(s[2], 27);
        ta[4] = rotr64(s[3], 41); ta[0] = rotr64(s[4], 59);
        tb[2] = rotr64(s[5], 7);  tb[3] = rotr64(s[6], 19); tb[4] = rotr64(s[7], 31);
        tb[0] = rotr64(s[8], 47); tb[1] = rotr64(s[9], 61);
        for (int i = 0; i < 5; i++) {
            tb[i] = rotr64(tb[i], R_MIX[i]) ^ ta[i];
            ta[i] -= rotl64(tb[i], R_ADD[i]);
        }
        uint64_t a[5], b[5], c[5], d[5];
        chi5_inv(ta, a); chi5_inv(tb, b);
        for (int i = 0; i < 5; i++) c[i] = a[i] ^ b[i];
        for (int i = 0; i < 5; i++) d[i] = c[(i + 4) % 5] ^ rotl64(c[(i + 1) % 5], 1);
        for (int i = 0; i < 5; i++) { a[i] ^= d[i]; b[i] ^= d[i]; }
        a[0] ^= DCA_RC20[r];
        b[0] ^= rotl64(DCA_RC20[r] ^ 0x9e3779b97f4a7c15ULL, 32);
        for (int i = 0; i < 5; i++) { s[i] = a[i]; s[5 + i] = b[i]; }
    }
}

int main(int argc, char **argv) {
    int shard = (argc > 1) ? atoi(argv[1]) : 0;
    int total = (argc > 2) ? atoi(argv[2]) : 1;
    long scale = (argc > 3) ? atol(argv[3]) : 1;
    long N = 2000000L * scale;
    rng_state = 0x7269676f72763232ULL ^ ((uint64_t)shard * 0x9e3779b97f4a7c15ULL);
    int lane = shard % 5;
    printf("Dual-Chi-ARX v2.2 | shard=%d/%d | lane=%d | N=%ld pairs\n", shard, total, lane, N);
    long cb[640] = {0}, cf[640] = {0};
    for (long t = 0; t < 100000; t++) {
        uint64_t m1[10], m2[10], f1[10], f2[10];
        for (int i = 0; i < 10; i++) m1[i] = m2[i] = splitmix64();
        m2[lane] ^= (1ULL << 63); m2[5 + lane] ^= (1ULL << 63);
        memcpy(f1, m1, sizeof(m1)); memcpy(f2, m2, sizeof(m2));
        dca_v22_inv(m1, 0, 2); dca_v22_inv(m2, 0, 2);
        dca_v22_fwd(f1, 2, 5); dca_v22_fwd(f2, 2, 5);
        for (int w = 0; w < 10; w++) {
            uint64_t db = m1[w] ^ m2[w], df = f1[w] ^ f2[w];
            for (int b = 0; b < 64; b++) {
                if ((db >> b) & 1ULL) cb[w * 64 + b]++;
                if ((df >> b) & 1ULL) cf[w * 64 + b]++;
            }
        }
    }
    int bb = 0, bf = 0; double mb = 0.0, mf = 0.0;
    for (int i = 0; i < 640; i++) {
        double vb = fabs((double)cb[i] / 100000.0 - 0.5);
        double vf = fabs((double)cf[i] / 100000.0 - 0.5);
        if (vb > mb) { mb = vb; bb = i; }
        if (vf > mf) { mf = vf; bf = i; }
    }
    int splits[3][2] = {{2, 3}, {3, 3}, {3, 4}};
    for (int si = 0; si < 3; si++) {
        int rb = splits[si][0], rf = splits[si][1];
        long ob = 0, of = 0, ox = 0;
        for (long t = 0; t < N; t++) {
            uint64_t m1[10], m2[10], f1[10], f2[10];
            for (int i = 0; i < 10; i++) m1[i] = m2[i] = splitmix64();
            m2[lane] ^= (1ULL << 63); m2[5 + lane] ^= (1ULL << 63);
            memcpy(f1, m1, sizeof(m1)); memcpy(f2, m2, sizeof(m2));
            dca_v22_inv(m1, 0, rb); dca_v22_inv(m2, 0, rb);
            dca_v22_fwd(f1, rb, rb + rf); dca_v22_fwd(f2, rb, rb + rf);
            int xb = (int)(((m1[bb / 64] ^ m2[bb / 64]) >> (bb % 64)) & 1ULL);
            int xf = (int)(((f1[bf / 64] ^ f2[bf / 64]) >> (bf % 64)) & 1ULL);
            ob += xb; of += xf; ox += (xb ^ xf);
        }
        double sig = sqrt(0.25 / (double)N);
        double eb = fabs((double)ob / N - 0.5), ef = fabs((double)of / N - 0.5), ex = fabs((double)ox / N - 0.5);
        printf("  OOS sym-MSB %dR (%dB+%dF): bwd=%.5f (z=%.2f) | fwd=%.5f (z=%.2f) | xor_pair=%.5f (z=%.2f)\n",
               rb + rf, rb, rf, eb, eb / sig, ef, ef / sig, ex, ex / sig);
    }
    return 0;
}
