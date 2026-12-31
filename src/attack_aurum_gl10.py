import argparse
import time

P = (1 << 64) - (1 << 32) + 1
T = 10
ROW = [28, 14, 17, 20, 25, 30, 7, 3, 18, 12]
M = [[ROW[(j - i) % T] for j in range(T)] for i in range(T)]

def make_rcs(seed, rounds=30):
    z = seed & ((1 << 64) - 1)
    out = []
    for _ in range(rounds):
        row = []
        for _ in range(T):
            z = (z + 0x9e3779b97f4a7c15) & ((1 << 64) - 1)
            v = z
            v = ((v ^ (v >> 30)) * 0xbf58476d1ce4e5b9) & ((1 << 64) - 1)
            v = ((v ^ (v >> 27)) * 0x94d049bb133111eb) & ((1 << 64) - 1)
            v = (v ^ (v >> 31)) % P
            row.append(v)
        out.append(row)
    return out

def poly_add(a, b):
    n = max(len(a), len(b))
    out = [((a[i] if i < len(a) else 0) + (b[i] if i < len(b) else 0)) % P for i in range(n)]
    while len(out) > 1 and out[-1] == 0:
        out.pop()
    return out

def poly_mul(a, b):
    out = [0] * (len(a) + len(b) - 1)
    for i, x in enumerate(a):
        if x == 0:
            continue
        for j, y in enumerate(b):
            out[i + j] = (out[i + j] + x * y) % P
    while len(out) > 1 and out[-1] == 0:
        out.pop()
    return out

def poly_pow(a, e):
    res = [1]
    base = a
    while e > 0:
        if e & 1:
            res = poly_mul(res, base)
        base = poly_mul(base, base)
        e >>= 1
    return res

def mat_mul_poly(st):
    ml = max(len(u) for u in st)
    padded = [s + [0] * (ml - len(s)) for s in st]
    return [[sum(M[i][j] * c for j, c in enumerate(col)) % P for col in zip(*padded)] for i in range(T)]

def build_cico_poly(rf, rp, rcs):
    st = [[0, 1]] + [[0] for _ in range(T - 1)]
    r_idx = 0
    for _ in range(rf):
        for i in range(T):
            st[i] = poly_add(st[i], [rcs[r_idx][i]])
            st[i] = poly_pow(st[i], 7)
        st = mat_mul_poly(st)
        r_idx += 1
    for _ in range(rp):
        for i in range(T):
            st[i] = poly_add(st[i], [rcs[r_idx][i]])
        st[0] = poly_pow(st[0], 7)
        st = mat_mul_poly(st)
        r_idx += 1
    return st[0]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--shard", type=int, default=0)
    ap.add_argument("--total-shards", type=int, default=1)
    ap.add_argument("--scale", type=int, default=1)
    args = ap.parse_args()
    print(f"Aurum-GL10 | shard={args.shard}/{args.total_shards} | Goldilocks p=2^64-2^32+1")
    rcs = make_rcs(args.shard + 1, 10)
    for rf, rp in [(0, 1), (0, 2), (1, 1)]:
        t0 = time.time()
        poly = build_cico_poly(rf, rp, rcs)
        dt = (time.time() - t0) * 1000.0
        print(f"  CICO-1 poly ({rf}F+{rp}P): deg={len(poly)-1} | build={dt:.2f} ms | lead={poly[-1]:016x}")
    rcs30 = make_rcs(0x417572756d474c31 + args.shard, 30)
    x0 = 123456789 + args.shard
    s = [x0] + [0] * (T - 1)
    for r in range(30):
        for i in range(T):
            s[i] = (s[i] + rcs30[r][i]) % P
        if r < 4 or r >= 26:
            s = [pow(v, 7, P) for v in s]
        else:
            s[0] = pow(s[0], 7, P)
        s = [sum(M[i][j] * s[j] for j in range(T)) % P for i in range(T)]
    t_var = pow((x0 + rcs30[0][0]) % P, 7, P)
    s_skip = [sum(M[i][j] * (t_var if j == 0 else pow(rcs30[0][j], 7, P)) for j in range(T)) % P for i in range(T)]
    for r in range(1, 30):
        for i in range(T):
            s_skip[i] = (s_skip[i] + rcs30[r][i]) % P
        if r < 4 or r >= 26:
            s_skip = [pow(v, 7, P) for v in s_skip]
        else:
            s_skip[0] = pow(s_skip[0], 7, P)
        s_skip = [sum(M[i][j] * s_skip[j] for j in range(T)) % P for i in range(T)]
    print(f"  Full 30R R1-skip exact match: {s == s_skip}")

if __name__ == "__main__":
    main()
