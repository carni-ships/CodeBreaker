# CodeBreaker

Primary cryptanalysis focus: **`Dual-Chi-ARX v2.2`** (640-bit, 20 rounds, constant-time, Lean 4.33.1 verified).

## Primary Target
- `dca_v22` — **Dual-Chi-ARX v2.2** (640-bit, `R_ADD={11,23,31,47,59}`, `R_MIX={17,30,43,56,3}`, distinct deltas `{6,7,12,9,8}`, asymmetric fractional-$\pi$ RCs): 5R/6R/7R `sym-MSB` middle-out sweep + `constant-time-audit`.

## Parked / Reference Targets
- `dca_v21` — superseded by `v2.2` (had `R_MIX - R_ADD = 6` collision on lanes `0,1,2`).
- `dca_320` — 32-bit GPU-native ALU twin (`12R–16R`, Lean 4.33.1 verified).
- `chiloom` — pure `GF(2)` depth-1 FHE/MPC prototype (`9R` broken at `dim=17`).
- `hadtile_v1` — negative result (`R6` broken at `z=+5.06σ`, `16M` pairs).
- `aurum_gl10` — Goldilocks prime-field STARK prototype (`30R` R1-skip verified).

## Running Focused `dca_v22` Sweeps
1. Open **Actions → Cryptanalysis Sharded Sweep → Run workflow**.
2. Set `target=dca_v22`, `shards=8`, `trials_scale=4`.
3. Results auto-commit to `results/latest_summary.md` on `main`.
