# XENO-CC

**A compiler pass that ships tensors compressed and decodes them inside the FMA.**

XENO-CC profiles a static BF16 tensor at build time, picks the best XENO-SIMD v7
encoding, embeds the blob with `.incbin`, and rewrites the consumer loop into a
call to `xeno_v7_gemv_blk`: the weight is decoded and multiplied in registers, so
it is never materialized in memory.

[![Code](https://img.shields.io/badge/source-this%20repository-blue)]()
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)

## Pipeline

```
gen_tensor.c   -> W.bf16          (the static tensor)
xeno_pack.exe  -> v7 profile + blob
xenocc.py      -> xeno.c          (loop lowered to xeno_v7_gemv_blk)
gcc            -> xeno.exe       (blob linked, no weight materialization)
```

## Measured here (48 MiB tensor, 12288 x 2048, i7-7660U 2C/4T)

| Variant | ELF on disk | Latency | vs `gcc -O3` |
|---|---:|---:|---:|
| `NAIVE_O3` | 50,387,820 B | 17.51 ms | 1.00x |
| `HAND_AVX2_RAW` | 50,387,820 B | 3.49 ms | 5.02x |
| **`XENO-CC`** | **37,865,248 B (75.14%)** | **10.73 ms** | **1.63x** |

The size result reproduces exactly (-24.86% ELF). The speedup does not: the
paper reports 4.90x vs `gcc -O3` and 1.62x vs hand AVX2 on 8 cores, while on this
2-core machine XENO-CC is 1.63x vs `gcc -O3` but **0.33x of hand AVX2**. The
saved bandwidth no longer pays for the `vpshufb` decode. Checksums agree across
the three variants.

## Honest limits

- The gain is a bandwidth/cores trade: it needs memory bandwidth to win.
- Only static tensors: the tensor must be known at build time.
- The decoder is AVX2 + BMI2; no portable fallback is benchmarked.

## Status

The sources are published here under `xenocc/` (compiler driver, tensor
generator, packer, and the `demo/` naive / hand-AVX2 / XENO-CC variants), with
`core/xeno_core.h` at the root. The monorepo remains the source of truth for the
full pipeline.

Verified from this tree with MinGW: `gen_tensor.c`, `xeno_pack.c` and the demo
sources build; the 48 MiB tensor and the ELF binaries are regenerated, not
committed.

Re-ran the whole pipeline here (Windows, MinGW gcc 15.2, 2 threads, one run):

```
W.bf16  50,331,648 B
[xeno_pack] 25,165,824 weights -> 37,809,503 B (75.12%), 1536 blocks
NAIVE_O3     : 33.884 ms  checksum=-390.984425
HAND_AVX2_RAW:  3.937 ms  checksum=-390.984936
XENO-CC      : 12.844 ms  checksum=-390.984910  (PE 37,865,248 B = 75.14%)
```

The size result reproduces exactly (37,865,248 B, 75.14% of the raw variant).
XENO-CC is 2.64x faster than `gcc -O3` here but **0.31x of hand AVX2**
(consistent with the 0.33x above). Checksums agree to ~1e-6 relative, not
bit-for-bit, because the three variants sum in different orders.

## License

MIT.
