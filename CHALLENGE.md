# Dual-Chi-ARX v3 & v2.2 — Reduced-Round Cryptanalysis Challenge

**Status:** Experimental research prototypes — **NOT for production use** and **NOT NIST-approved**.

## Primary Target: `Dual-Chi-ARX v3` (`640-bit`, `20R`)
- State: 10 x 64-bit words viewed as two 5-lane rings `A = (a0..a4)`, `B = (b0..b4)`.
- `DCA_RC20[0..19]`: first 20 64-bit fractional-pi words (`0x243f6a8885a308d3` .. `0x7b54a41dc25a59b5`).
- Constants: `THETA_ROT = [5, 18, 37, 51, 20]`, `R_ADD = [11, 23, 31, 47, 59]`, `R_MIX = [17, 30, 43, 56, 3]`, `RHO_A = [1, 13, 27, 41, 59]`, `SIG_B = [7, 19, 31, 47, 61]`.
- Per round `r`:
  1. `a[0] ^= DCA_RC20[r]; b[0] ^= rotl64(DCA_RC20[r] ^ 0x9e3779b97f4a7c15ULL, 32);`
  2. Rotated self-inverse theta (`theta_v3`):
     `c[i] = a[i] ^ rotl64(b[i], THETA_ROT[i]); d[i] = c[(i+4)%5] ^ rotl64(c[(i+1)%5], 1); a[i] ^= d[i]; b[i] ^= rotr64(d[i], THETA_ROT[i]);`
  3. Parallel chi5 on `A` and `B`: `t[i] = x[i] ^ (~x[(i+1)%5] & x[(i+2)%5])`.
  4. Coupled ARX mix: `ta[i] += rotl64(tb[i], R_ADD[i]); tb[i] = rotl64(tb[i] ^ ta[i], R_MIX[i]);`
  5. Lane rotation & coprime shuffle: `a[i] = rotl64(ta[(i+1)%5], RHO_A[i]); b[i] = rotl64(tb[(i+2)%5], SIG_B[i]);`

### `v3` All-Zero Input Challenge Vectors (`s[0..4]`)
- `6R`: `492aa888f5f12836 366888e818fc48e2 b16b75528fe9c356 251d0cda5cb94bb5 23c632b65d781ff8`
- `7R`: `8d82a44395aab8af 43d6120487e16009 d957f932b20d691d 7cedd518a2ce72bc ca0d1cfa7df1fdda`
- `8R`: `82c23e25c670b805 58aeb7ee43d2cf49 c823382bd97e73d0 a399f8a6a6567513 c9abfeabb2749163`
- `20R`: `9002828f6e52cbb3 bd736b0c4e593a43 0373f63e3a0bb480 734079596107b6c2 8d0704eaf0ef78df`

### `v3` 20R Sponge KATs (`pad10*1` `0x06`/`0x80`, LE 64-bit lanes)
- **`DCA-v3-Hash-256` (`r=128b, c=512b`, primary PQ-sized target):**
  - `""` = `88004fe69ee5f5e1a005a0f2bbf57cfe4590454d39e483e8d98e3c689f2bb6aa`
  - `"abc"` = `b3c1e0f099e0238312273293803c0207cfce7b6ea618b27c3589acefa633c1bf`
- **`DCA-v3-Hash-128` (`r=384b, c=256b`, classical-only — NOT PQ-adequate):**
  - `""` = `9b5a7a7a0f8cc193c69faec79cde968d`
  - `"abc"` = `ea57ceea5d0d08c789d9d5fad2051bb3`

### Open Targets (`Dual-Chi-ARX v3`)
1. **Black-box distinguisher:** `4R`, `5R`, `6R`, `7R`, or `8R` (current `64M` sweep `4 x 16M`/lane: `5R max 1b z = 3.80`, `6R z <= 3.21`, `7R z <= 3.74` — all `HELD`).
2. **Inside-out (known-middle) distinguisher:** `8R` (current best: `7R` broken via `L3:63->L1:43_nat` + 4b `chi-iso` filter, `p = 0.31564`, `TOP z = 72.23`, `BOT A[2].27 |b| = 0.01574`, `z = 16.12`, `1M` filt).

### Verified `v3` vs `v2.2` Results
- **Formal & C99 Audit:** Lean 4.33.1 `20R` exact bijectivity proved (`0` errors, `0` warnings, `0 sorry`); `0 cmov/div/idiv` in `objdump`; `1000/1000` inverse; `157.0 ns/perm` (`+0.96%` vs `v2.2` `155.5 ns/perm`).
- **CP-SAT `W=64` Differential Bounds (OR-Tools 9.14):**
  - `1R`/`2R` native `ker(theta)`: `v3 OPT = 5 / 72-74` (vs `v2.2 OPT = 5 / 43`, `+29-31` bits).
  - `2R` unconstrained: `v3 FEAS = 31 [13,18]` (vs `v2.2 FEAS = 17 [5,12]`, `+14` bits).
  - `3R` `R1=nat-ker`: `v3 w = 84 [11,5,68]` (`OPT, OPT`, `L1`; vs `v2.2 w = 56 [13,5,38]`, `+28` bits).
  - `3R` `nat-MSB-A`: `L0 lb = 136`, `L1 lb = 122`.
  - `2R` hull clustering (`v3 nat-MSB-A L0`): strictly `1` trail (`weights=[72]`, gain `0.000` bits).
- **CP-SAT `W=64` Pure Linear:** `v3 1R OPT = 1` (`z=707.42`), `2R OPT = 7` (`M1.A[0]@1`, `z=10.59`, same as `v2.2`).
- **`3R` `NB-DL-extra` (OOS):** `v3 A[0].52 |b|=0.003904, z=15.99` (`16M`) vs `v2.2 B[4].38 |b|=0.077335, z=79.19` (`1M`) — `19.8x` smaller `|b|`.
- **Quantum `MAXDEPTH = 2^64` Preimage Estimate (`Hash-256`, `4 T`/AND):** `DCA-v3 (20R)` Gidney `log2(T) = 219.85` / Cuccaro `221.26` vs `Keccak-f[1600] (24R)` `215.12`. (Keyed mode note: use sponge/duplex, not Even-Mansour, to avoid generic Q2 period attacks.)

---

## Historical Baseline: `Dual-Chi-ARX v2.2` (`640-bit`, `20R`, symmetric `theta`)
- `6R`: `790aaf03f6ae9691 4ad6c8dcab841bb6 c082f72f16e4b3f8 a91764aaa578057e 80b90af79c1ff6bc`
- `7R`: `24d1c60421ff5737 7edda4829a9ee8f0 f3651b410732c8a7 4c84fb1ef29c68a4 b41d4d0fdb74939b`
- `8R`: `34869a3ee90cfef0 00bc81afd2720408 da13be929b8d0b65 15b7c82627801504 f06c3287db5830a2`
- `20R`: `6f1e155fbcb9c38b bd62bf3ea6a6af4d a44043b1459e202f ffa92c02d32edac8 fe62e02feae7957f`
- `v2.2` `64M` black-box: `5R` broken (`z = 18.49-42.64`), `6R z <= 1.12`, `7R z <= 1.23`.
- `v2.2` `7R` inside-out: `SYM_0:63_3:60_filt2` (`p = 0.39754`, `BOT z = 158.89`, `2M` filt); `8R` held.
