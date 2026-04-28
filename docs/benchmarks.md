# Benchmarks — Tomato Harvest SDK

> Performance results documented per release.

---

## Phase 1 (v0.1.0)

Vision pipeline not yet implemented. Benchmark targets will be registered in Phase 2.

---

## Target Metrics (Phase 2+)

| Metric | Target | Platform |
|--------|--------|----------|
| Analysis latency (1280px image) | < 500 ms | Raspberry Pi 4 |
| Analysis latency (1280px image) | < 100 ms | Linux x86_64 |
| Memory per SDK instance | < 50 MB | Both |
| Throughput | > 5 images/min | Raspberry Pi 4 |

---

## Benchmark Command

```bash
cmake .. -DCMAKE_BUILD_TYPE=Release -DBUILD_BENCHMARKS=ON
make -j$(nproc)

./tests/benchmark/harvest_benchmark \
  --benchmark_format=json > docs/benchmarks_latest.json
```

---

*Results will be added after Phase 2 implementation.*
