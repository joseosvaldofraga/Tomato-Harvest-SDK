# Tomato Harvest SDK — Benchmarks

A performance do SDK (em especial a *pipeline* de visão da Fase 2 e matemática da Fase 3) é medida utilizando a biblioteca [Google Benchmark](https://github.com/google/benchmark).

O executável de benchmark constrói imagens sintéticas completas de tomates na memória C++ nas resoluções `720p`, `1080p` e `4K` e dispara milhares de iterações medindo a latência (em milissegundos).

## Como compilar e executar o Benchmark

Para medir os tempos de latência da detecção nativa em seu hardware (ex: PC de desenvolvimento ou Raspberry Pi 4), basta realizar a compilação no modo **Release**.

```bash
# 1. Entre na pasta build
cd build/

# 2. Configure a compilação otimizada em Release
cmake -DCMAKE_BUILD_TYPE=Release ..

# 3. Compile com todas as threads disponíveis
make -j$(nproc)

# 4. Rode o executável do Google Benchmark
./tests/harvest_benchmark
```

### Exemplo de Saída Esperada

Você verá uma tabela similar a esta com a variação do tempo conforme a resolução da imagem fornecida ao SDK C++ nativo:

```text
2026-04-28T14:00:00-03:00
Running ./tests/harvest_benchmark
Run on (16 X 4800 MHz CPU s)
CPU Caches:
  ...
-------------------------------------------------------------------------
Benchmark                               Time             CPU   Iterations
-------------------------------------------------------------------------
BM_HarvestAnalyze/1280/720           1.25 ms         1.25 ms          550
BM_HarvestAnalyze/1920/1080          2.80 ms         2.80 ms          250
BM_HarvestAnalyze/3840/2160          8.45 ms         8.45 ms           80
```

> [!TIP]
> **Raspberry Pi 4 / Edge Devices:** Se os tempos no RPi4 excederem 150ms na resolução 1080p, recomenda-se habilitar o parâmetro `max_image_width = 800` no `HarvestConfig` (via Python ou C). Isso garante um downscale automático ultrarrápido preservando as precisões de detecção.
