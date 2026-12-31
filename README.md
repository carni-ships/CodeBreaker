# CodeBreaker

Sharded cryptanalysis suite for experimental symmetric permutations, powered by GitHub Actions (`strategy.matrix`, up to 20 concurrent Linux runners on the Free plan).

## Targets
- `dca_v21` — **Dual-Chi-ARX v2.1** (640-bit, pre-add cross-row rotation + row-`B` RC): 5R/6R/7R `sym-MSB` middle-out + 4R FWD scan.
- `dca_320` — **Dual-Chi-ARX-320** (320-bit, 32-bit GPU-native ALU twin): 3R–5R `sym-MSB` FWD DL scans.
- `chiloom` — **ChiLoom-640** (640-bit, pure `GF(2)`): paired $\theta$-cancel conditional cubes (`7R/8R/9R`, `dim=9/17/18`).
- `hadtile_v1` — **HadTile-1024-AES v1** (1024-bit, `H8 mod 256`): `L_c7(r0,r7)` 2-adic parity leak sweep (`R5–R7`).
- `aurum_gl10` — **Aurum-GL10** (Goldilocks $p = 2^{64} - 2^{32} + 1$, `4F+22P+4F`): reduced-round CICO-1 polynomial degree & R1-skip verification.

## How to Run on GitHub Actions
1. Push these files (including `.github/workflows/cryptanalysis.yml`) to `main`.
2. Open the **Actions** tab → **Cryptanalysis Sharded Sweep** → **Run workflow**.
3. Pick `target` (`all` or a single primitive), `trials_scale` (`1`, `4`, `16`), and `shards` (`1`, `2`, `4`, `8`).
4. Combined shard outputs appear in the workflow **Summary** and downloadable artifacts (`14`-day retention).
