#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static inline uint32_t rotl32(uint32_t x, int r) { r &= 31; return (r == 0) ? x : ((x << r) | (x >> (32 - r))); }

static uint64_t rng_state;
static inline uint32_t rand32(void) {
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return (uint32_t)((z ^ (z >> 31)) >> 16);
}

static const uint32_t DCA32_RC[20] = {
    0x243f6a88u, 0x85a308d3u, 0x13198a2eu, 0x03707344u,
    0xa4093822u, 0x299f31d0u, 0x082efa98u, 0xec4e6c89u,
    0x452821e6u, 0x38d01377u, 0xbe5466cfu, 0x34e90c6cu,
    0xc0ac29b7u, 0xc97c50ddu, 0x3f84d5b5u, 0xb5470917u,
    0x9216d5d9u, 0x8979fb1bu, 0xd1310ba6u, 0x98dfb5acu,
};

static void dca320_fwd(uint32_t s[10], int r0, int r1) {
    uint32_t a0 = s[0], a1 = s[1], a2 = s[2], a3 = s[3], a4 = s[4];
    uint32_t b0 = s[5], b1 = s[6], b2 = s[7], b3 = s[8], b4 = s[9];
    for (int r = r0; r < r1; r++) {
        a0 ^= DCA32_RC[r]; b0 ^= rotl32(DCA32_RC[r] ^ 0x9e3779b9u, 16);
        uint32_t c0 = a0 ^ b0, c1 = a1 ^ b1, c2 = a2 ^ b2, c3 = a3 ^ b3, c4 = a4 ^ b4;
        uint32_t d0 = c4 ^ rotl32(c1, 1), d1 = c0 ^ rotl32(c2, 1), d2 = c1 ^ rotl32(c3, 1);
        uint32_t d3 = c2 ^ rotl32(c4, 1), d4 = c3 ^ rotl32(c0, 1);
        a0 ^= d0; a1 ^= d1; a2 ^= d2; a3 ^= d3; a4 ^= d4;
        b0 ^= d0; b1 ^= d1; b2 ^= d2; b3 ^= d3; b4 ^= d4;
        uint32_t ta0 = a0 ^ (~a1 & a2), ta1 = a1 ^ (~a2 & a3), ta2 = a2 ^ (~a3 & a4);
        uint32_t ta3 = a3 ^ (~a4 & a0), ta4 = a4 ^ (~a0 & a1);
        uint32_t tb0 = b0 ^ (~b1 & b2), tb1 = b1 ^ (~b2 & b3), tb2 = b2 ^ (~b3 & b4);
        uint32_t tb3 = b3 ^ (~b4 & b0), tb4 = b4 ^ (~b0 & b1);
        ta0 += rotl32(tb0, 5);  tb0 = rotl32(tb0 ^ ta0, 7);
        ta1 += rotl32(tb1, 11); tb1 = rotl32(tb1 ^ ta1, 15);
        ta2 += rotl32(tb2, 17); tb2 = rotl32(tb2 ^ ta2, 22);
        ta3 += rotl32(tb3, 23); tb3 = rotl32(tb3 ^ ta3, 26);
        ta4 += rotl32(tb4, 29); tb4 = rotl32(tb4 ^ ta4, 3);
        a0 = rotl32(ta1, 1);  a1 = rotl32(ta2, 7);  a2 = rotl32(ta3, 13);
        a3 = rotl32(ta4, 19); a4 = rotl32(ta0, 27);
        b0 = rotl32(tb2, 3);  b1 = rotl32(tb3, 9);  b2 = rotl32(tb4, 15);
        b3 = rotl32(tb0, 21); b4 = rotl32(tb1, 29);
    }
    s[0] = a0; s[1] = a1; s[2] = a2; s[3] = a3; s[4] = a4;
    s[5] = b0; s[6] = b1; s[7] = b2; s[8] = b3; s[9] = b4;
}

int main(int argc, char **argv) {
    int shard = (argc > 1) ? atoi(argv[1]) : 0;
    int total = (argc > 2) ? atoi(argv[2]) : 1;
    long scale = (argc > 3) ? atol(argv[3]) : 1;
    long N = 1000000L * scale;
    rng_state = 0xc0ffee1234567890ULL ^ ((uint64_t)shard * 0x9e3779b97f4a7c15ULL);
    int lane = shard % 5;
    printf("Dual-Chi-ARX-320 | shard=%d/%d | lane=%d | N=%ld pairs\n", shard, total, lane, N);
    for (int R = 3; R <= 5; R++) {
        long cnt[320] = {0};
        for (long t = 0; t < N; t++) {
            uint32_t s1[10], s2[10];
            for (int i = 0; i < 10; i++) s1[i] = s2[i] = rand32();
            s2[lane] ^= (1u << 31); s2[5 + lane] ^= (1u << 31);
            dca320_fwd(s1, 0, R); dca320_fwd(s2, 0, R);
            for (int w = 0; w < 10; w++) {
                uint32_t d = s1[w] ^ s2[w];
                for (int b = 0; b < 32; b++) if ((d >> b) & 1u) cnt[w * 32 + b]++;
            }
        }
        double max_b = 0.0; int best_i = 0;
        for (int i = 0; i < 320; i++) {
            double b = fabs((double)cnt[i] / N - 0.5);
            if (b > max_b) { max_b = b; best_i = i; }
        }
        printf("  sym-MSB %dR FWD: best s[%d].%2d | max|b|=%.5f (z=%.2f)\n",
               R, best_i / 32, best_i % 32, max_b, max_b / sqrt(0.25 / (double)N));
    }
    return 0;
}
