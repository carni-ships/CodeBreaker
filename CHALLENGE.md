# Dual-Chi-ARX v2.2 — Reduced-Round Cryptanalysis Challenge

**Status:** Experimental research prototype — **NOT for production use** and **NOT NIST-approved**.

## Specification (`640-bit`, `20R`)
- State: 10 x 64-bit words viewed as two 5-lane rings `A = (a0..a4)`, `B = (b0..b4)`.
- `DCA_RC20[0..19]`: first 20 64-bit fractional-pi words (`0x243f6a8885a308d3` .. `0x7b54a41dc25a59b5`).
- Per round `r`:
  1. `a0 ^= DCA_RC20[r]; b0 ^= rotl64(DCA_RC20[r] ^ 0x9e3779b97f4a7c15ULL, 32);`
  2. Self-inverse theta: `c[i] = a[i] ^ b[i]; d[i] = c[(i+4)%5] ^ rotl64(c[(i+1)%5], 1); a[i] ^= d[i]; b[i] ^= d[i];`
  3. Parallel chi5 on `A` and `B`: `t[i] = x[i] ^ (~x[(i+1)%5] & x[(i+2)%5])`.
  4. Coupled ARX mix (`R_ADD = [11,23,31,47,59]`, `R_MIX = [17,30,43,56,3]`, distinct `(R_MIX - R_ADD) mod 64 = {6,7,12,9,8}`):
     `ta[i] += rotl64(tb[i], R_ADD[i]); tb[i] = rotl64(tb[i] ^ ta[i], R_MIX[i]);`
  5. Lane rotation & coprime shuffle: `a[i] = rotl64(ta[(i+1)%5], RHO_A[i])` (`[1,13,27,41,59]`), `b[i] = rotl64(tb[(i+2)%5], SIG_B[i])` (`[7,19,31,47,61]`).

## All-Zero Input Challenge Vectors (`s[0..4]`)
- `6R` (`RC0..5`): `790aaf03f6ae9691 4ad6c8dcab841bb6 c082f72f16e4b3f8 a91764aaa578057e 80b90af79c1ff6bc`
- `7R` (`RC0..6`): `24d1c60421ff5737 7edda4829a9ee8f0 f3651b410732c8a7 4c84fb1ef29c68a4 b41d4d0fdb74939b`
- `8R` (`RC0..7`): `34869a3ee90cfef0 00bc81afd2720408 da13be929b8d0b65 15b7c82627801504 f06c3287db5830a2`
- `20R` (`RC0..19`): `6f1e155fbcb9c38b bd62bf3ea6a6af4d a44043b1459e202f ffa92c02d32edac8 fe62e02feae7957f`

## Open Targets
1. **Black-box distinguisher:** `6R`, `7R`, or `8R` (current best: `5R` broken, `64M` OOS pairs, `z = 18.49–42.64`; `6R z <= 1.12`, `7R z <= 1.23`).
2. **Inside-out (known-middle) distinguisher:** `8R` (current best: `7R` broken via `2B+2R_BCT+3F` at `kb=29`, `4M` OOS tuples, `p = 0.38528`, `TOP z = 517.60`, `BOT z = 9.48`, `JOINT z = 2.73`).

## Verified `8R` Resistance & CP-SAT Differential Bounds (`W=64`, OR-Tools 9.14)
- `sym-MSB L0`: `1R OPTIMAL = 5` (`0.10s`), `2R OPTIMAL = 43` (`0.49s`).
- `kb=29` boomerang exit (`dA[1]=1<<63, dB[1]=1<<29`): `2R OPTIMAL = 133` (`6.35s`), `3R FEASIBLE = 428` (`lb=149`).
- `R_ADD`-matched asymmetric bottom (`dA[w]=1<<63, dB[w]=1<<(63-R_ADD[w])`, `2R`):
  - `L0 (b=52)`: `FEASIBLE = 167` (`lb=163`)
  - `L1 (b=40)`: `OPTIMAL = 158` (`14.18s`)
  - `L2 (b=32)`: `OPTIMAL = 158` (`7.17s`)
  - `L3 (b=16)`: `FEASIBLE = 165` (`lb=158`)
  - `L4 (b=4)`: `OPTIMAL = 139` (`9.68s`)
- `8R` asymmetric `R_ADD`-matched (`L1`, `2M` tuples): `TOP c[1].54 z = 149.64`, `BOT s[9].63 z = 3.42` (held); min HW `3F=260/640`, `4F=258/640`.
- `4F` (`r=4..7`) linear-mask sweep (all 5 lanes, `2M` pairs/lane, `1,610` masks/lane): `max z = 3.79` (noise floor).
- `8R` `TOP`-conditioned bottom residual (`L1`, `4M` tuples): `TOP 2p-1 = 0.10721`, max conditional bottom diff `c[4].7 z = 3.11` (held).
- Lean 4.33.1 exact 20R bijectivity proofs verified (`0` errors, `0` warnings, `0 sorry`).

## Reference Digests (`20R`)
- `DCA-v2.2-Hash-256("")` = `66349e272365597dcbd01cad05b000e076f9f80b792e526d5a1c314d541b2604`
- `DCA-v2.2-Hash-256("abc")` = `c4fd33810b5efddab0fe3f467de763fb9133b198d1d56df350c377688b89ae94`
- `DCA-v2.2-Hash-128("")` = `a50f63d017bfd40f5e7fd3079d4ad41f`
- `DCA-v2.2-Hash-128("abc")` = `5126ef920572bf7f26349c9488ee4fa3`
