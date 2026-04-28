# CLAUDE.md — Tomato Harvest SDK

> Instruções para o agente de IA entender, navegar e contribuir com este projeto.

-----

## O que é este projeto

Engine em C++ que estima volume de colheita de tomate a partir de imagens capturadas
por câmera de celular ou drone. Roda *100% offline*, sem dependência de nuvem.

Expõe uma *C API limpa* consumível por qualquer linguagem ou plataforma
(Python, Java, Kotlin, Swift, Dart/Flutter, Django, Node.js).

*Este é um SDK standalone.* Não tem dependência de nenhum produto ou serviço externo.
Qualquer sistema pode integrá-lo.

-----

## Problema que resolve

Produtores rurais não têm como estimar com precisão o volume de colheita antes
de negociar preço. A estimativa manual é imprecisa e trabalhosa. Soluções existentes
no mercado exigem internet, hardware caro ou são genéricas demais para tomaticultura.

*Este SDK resolve:*

- Contagem de frutos por planta via imagem comum de celular
- Estimativa de peso por amostragem visual
- Projeção de produção total para a área da lavoura
- Tudo offline, em hardware barato, com resultado em segundos

-----

## Cultura alvo

*Tomate* (Solanum lycopersicum) — variedades rasteiras e estaqueadas.

O SDK é calibrável para outras culturas de frutos, mas o modelo padrão
e os datasets de referência são focados em tomate.

-----

## Hardware suportado

|Plataforma            |Status          |
|----------------------|----------------|
|Linux x86_64          |✅ Principal     |
|Raspberry Pi 4 (ARM64)|✅ Suportado     |
|Android NDK (ARM64)   |🔄 Roadmap Fase 3|
|macOS Apple Silicon   |🔄 Roadmap Fase 3|

*Requisito mínimo:* 512MB RAM, câmera com resolução mínima de 2MP.

-----

## O que o SDK faz


Imagem (câmera/drone)
        ↓
  [Pré-processamento]      → normalização de cor, resize, denoising
        ↓
  [Segmentação]            → separa frutos do fundo foliar por HSV
        ↓
  [Detecção de frutos]     → conta frutos, extrai bounding boxes
        ↓
  [Estimativa de peso]     → regressão diâmetro aparente → peso real
        ↓
  [Projeção de lavoura]    → extrapola amostras para área total
        ↓
  HarvestEstimate { count, weight_kg, confidence, area_m2 }


-----

## Arquitetura do repositório


tomato-harvest-sdk/
├── CLAUDE.md                    # este arquivo
├── CMakeLists.txt               # build principal
├── LICENSE
├── README.md                    # documentação pública
│
├── include/
│   └── harvest_sdk.h            # C API pública — único contrato externo
│
├── src/
│   ├── image_preprocessor.hpp
│   ├── image_preprocessor.cpp   # normalização, resize, denoising
│   ├── fruit_segmentor.hpp
│   ├── fruit_segmentor.cpp      # segmentação HSV + morfologia
│   ├── fruit_detector.hpp
│   ├── fruit_detector.cpp       # contagem, bounding boxes, filtragem
│   ├── weight_estimator.hpp
│   ├── weight_estimator.cpp     # regressão tamanho → peso
│   ├── harvest_projector.hpp
│   ├── harvest_projector.cpp    # projeção para área total
│   └── harvest_sdk.cpp          # orquestração + C API wrapper
│
├── tests/
│   ├── unit/                    # testes por módulo isolado
│   ├── integration/             # pipeline completo com imagens reais
│   └── benchmark/               # latência, throughput, uso de memória
│
├── bindings/
│   ├── python/                  # pybind11
│   ├── java/                    # JNI para Android/backend Java
│   └── csharp/                  # P/Invoke para .NET
│
├── calibration/
│   ├── README.md                # como calibrar para nova variedade
│   ├── tools/                   # scripts de coleta e ajuste de modelo
│   └── profiles/
│       └── tomato_default.json  # coeficientes padrão (tomate rasteiro BR)
│
├── data/
│   └── samples/
│       ├── good/                # detecção esperada alta
│       ├── challenging/         # oclusão, iluminação ruim
│       └── ground_truth.json    # contagens validadas manualmente
│
├── docs/
│   ├── methodology.md           # matemática e algoritmos usados
│   ├── calibration.md           # guia de calibração por variedade
│   ├── api_reference.md         # documentação completa da C API
│   ├── integration_guide.md     # como integrar em diferentes stacks
│   └── benchmarks.md            # resultados de performance documentados
│
└── examples/
    ├── c_basic/                 # uso direto da C API
    ├── python_script/           # análise via binding Python
    └── rest_wrapper/            # exemplo de API REST em cima do SDK


-----

## C API pública

*Este é o contrato externo. Nunca quebre compatibilidade sem versionar.*

c
// include/harvest_sdk.h

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define HARVEST_SDK_VERSION_MAJOR 0
#define HARVEST_SDK_VERSION_MINOR 1
#define HARVEST_SDK_VERSION_PATCH 0

/* Opaque handle — implementação é privada */
typedef struct HarvestSDK HarvestSDK;

/* ─── Configuração ─────────────────────────────────────────── */

typedef struct {
    float confidence_threshold;   // 0.0–1.0, default 0.70
    int   max_image_width;        // resize se maior, default 1280px
    int   use_gpu;                // 0 = CPU only (default e recomendado)
    const char* calibration_file; // NULL = usa perfil padrão (tomate BR)
} HarvestConfig;

/* ─── Resultados ───────────────────────────────────────────── */

typedef struct {
    int    fruit_count;
    float  estimated_weight_kg;
    float  avg_fruit_diameter_cm;
    float  coverage_percent;
    float  confidence;             // 0.0–1.0
    int    error_code;             // 0 = sucesso
    char   error_msg[256];
} ImageResult;

typedef struct {
    float  total_weight_kg;
    float  weight_per_m2;
    float  weight_min_kg;          // intervalo de confiança — mínimo
    float  weight_max_kg;          // intervalo de confiança — máximo
    float  confidence;
    int    samples_used;
    int    samples_rejected;
} HarvestEstimate;

/* ─── Ciclo de vida ────────────────────────────────────────── */

HarvestSDK*     harvest_sdk_create(HarvestConfig config);
void            harvest_sdk_destroy(HarvestSDK* sdk);
void            harvest_sdk_reset(HarvestSDK* sdk);

/* ─── Análise ──────────────────────────────────────────────── */

ImageResult     harvest_sdk_analyze(
                    HarvestSDK*          sdk,
                    const unsigned char* image_data,
                    int                  width,
                    int                  height,
                    int                  channels    // 3=RGB, 4=RGBA
                );

ImageResult     harvest_sdk_analyze_file(
                    HarvestSDK* sdk,
                    const char* file_path
                );

/* ─── Projeção ─────────────────────────────────────────────── */

HarvestEstimate harvest_sdk_project(
                    HarvestSDK*        sdk,
                    const ImageResult* samples,
                    int                sample_count,
                    float              area_m2
                );

/* ─── Utilitários ──────────────────────────────────────────── */

const char*     harvest_sdk_version(void);
int             harvest_sdk_last_error(HarvestSDK* sdk);
const char*     harvest_sdk_error_string(int error_code);

#ifdef __cplusplus
}
#endif


-----

## Stack técnica

|Camada             |Tecnologia      |Justificativa                                  |
|-------------------|----------------|-----------------------------------------------|
|Engine core        |C++17           |Performance, controle de memória, portabilidade|
|Visão computacional|OpenCV 4.x      |Maturidade, suporte ARM, sem nuvem             |
|Build              |CMake 3.15+     |Portabilidade Linux / Android NDK / macOS      |
|Testes             |Google Test     |Padrão C++                                     |
|Benchmark          |Google Benchmark|Métricas reproduzíveis por terceiros           |
|Binding Python     |pybind11        |Consumo direto em scripts e backends           |
|Análise de memória |Valgrind        |Zero vazamentos antes de qualquer release      |

### Restrições de dependência

*Permitido:* OpenCV, pybind11, GTest, Google Benchmark, nlohmann/json.

*Proibido:* TensorFlow, PyTorch, ONNX Runtime, qualquer framework de ML pesado.
O SDK usa algoritmos clássicos de visão computacional — isso é uma feature, não limitação.
Mantém o binário leve, auditável e previsível para uso em produção.

-----

## Princípios de engenharia

### O que este SDK É

- Biblioteca standalone, sem dependência de serviços externos
- Algoritmos clássicos e auditáveis (sem caixa-preta de ML)
- Portável: Linux, ARM, Android (roadmap)
- Calibrável para diferentes variedades por arquivo JSON
- Licenciável para qualquer integrador

### O que este SDK NÃO É

- Não é um serviço web — não tem servidor embutido
- Não é uma aplicação — é uma biblioteca
- Não é genérico para qualquer cultura (foco é tomate)
- Não requer GPU, conexão de rede ou conta em nenhum serviço

### Regras de código


- C++17 puro, sem features experimentais ou vendor-specific
- Sem exceções lançadas pela API pública — use error_code
- RAII em todas as alocações — sem new/delete avulsos
- Funções acima de 40 linhas devem ser quebradas
- Todo módulo tem testes unitários antes de ser integrado
- Zero warnings com -Wall -Wextra -Wpedantic
- Nenhuma função da API pública altera estado global
- Thread safety: HarvestSDK* não é thread-safe por instância
  (crie uma instância por thread se necessário)


-----

## Como buildar

bash
# Dependências — Ubuntu/Debian
sudo apt install -y \
  build-essential cmake git \
  libopencv-dev \
  libgtest-dev \
  libbenchmark-dev \
  python3-dev pybind11-dev \
  valgrind

# Build de desenvolvimento
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j$(nproc)

# Build de release com benchmarks
cmake .. -DCMAKE_BUILD_TYPE=Release \
         -DBUILD_BENCHMARKS=ON \
         -DBUILD_PYTHON_BINDINGS=ON
make -j$(nproc)

# Rodar todos os testes
ctest --output-on-failure

# Verificar memória (obrigatório antes de release)
valgrind --leak-check=full --error-exitcode=1 \
  ./tests/integration/pipeline_tests

# Benchmark
./tests/benchmark/harvest_benchmark \
  --benchmark_format=json > docs/benchmarks_latest.json


-----

## Instruções para o agente de IA

### Antes de qualquer mudança

1. Leia include/harvest_sdk.h — é o contrato público imutável
1. Leia docs/methodology.md — entenda a matemática antes de otimizar
1. Leia calibration/profiles/tomato_default.json — entenda os parâmetros
1. Nunca altere assinaturas públicas sem versionar (VERSION_MAJOR++)

### Ao implementar um novo módulo


1. Crie src/<modulo>.hpp com a interface interna
2. Implemente src/<modulo>.cpp
3. Crie tests/unit/test_<modulo>.cpp
4. Confirme que todos os testes passam
5. Integre em harvest_sdk.cpp como último passo
6. Atualize docs/api_reference.md se houver mudança externa


### Ao otimizar performance


1. Rode benchmark ANTES → registre os números
2. Implemente a otimização
3. Rode benchmark DEPOIS → documente o delta no commit
4. Rode Valgrind → otimização não pode introduzir vazamento


### Ao encontrar um bug


1. Escreva um teste que reproduz o bug (vai falhar)
2. Corrija o código
3. Confirme que o teste passa
4. Confirme que nenhum outro teste quebrou


### Formato de commits


feat(detector): suporte a frutos parcialmente ocluídos
fix(segmentor): falso positivo em folhas amareladas corrigido
perf(preprocessor): latência -40% com resize antecipado
test(projector): caso de baixa densidade de plantio
docs(api): documenta comportamento quando confidence = 0
calibration(tomato): adiciona perfil para variedade Débora


-----

## Modelo de distribuição

*Open Source (MIT)*
Adoção ampla, contribuições da comunidade.
Monetização via suporte, calibração customizada e integração.

*Licença Comercial*
Para empresas que não querem expor código proprietário que integra o SDK.
Fee por produto ou por volume de análises.

*White Label + Calibração*
Cooperativas e agtechs recebem o SDK pré-calibrado para sua cultura e região
com suporte dedicado. Modelo de receita recorrente.

-----

## Roadmap

### Fase 1 — Fundamentos

- [ ] Estrutura de repositório e CMakeLists.txt
- [ ] include/harvest_sdk.h completo e versionado
- [ ] Estruturas de dados internas (buffers, tipos)
- [ ] Testes unitários das estruturas base
- [ ] CI: build + test automatizados (GitHub Actions)

### Fase 2 — Pipeline de visão

- [ ] ImagePreprocessor — normalização HSV, resize adaptativo
- [ ] FruitSegmentor — segmentação por faixa de cor + morfologia
- [ ] FruitDetector — contagem por contornos, filtragem de ruído
- [ ] Dataset inicial: 50 imagens com ground truth manual

### Fase 3 — Estimativa e projeção

- [ ] WeightEstimator — regressão diâmetro → peso com intervalos
- [ ] HarvestProjector — extrapolação por área com confiança
- [ ] Sistema de calibração por arquivo JSON
- [ ] Perfil padrão validado com dados reais

### Fase 4 — Empacotamento e distribuição

- [ ] Python bindings via pybind11
- [ ] Exemplo REST wrapper em Python/FastAPI
- [ ] Benchmark documentado em hardware real (PC + Raspberry Pi 4)
- [ ] README público com GIF de detecção funcionando
- [ ] Primeira release v0.1.0

### Fase 5 — Expansão

- [ ] Android NDK build
- [ ] Java/Kotlin bindings
- [ ] Suporte a outras culturas (cebola, alho, batata)
- [ ] CLI standalone para uso direto no terminal

-----

## Referências técnicas

- [OpenCV — Segmentação por cor HSV](https://docs.opencv.org/4.x/df/d9d/tutorial_py_colorspaces.html)
- [OpenCV — Detecção de contornos](https://docs.opencv.org/4.x/d4/d73/tutorial_py_contours_begin.html)
- [pybind11 documentation](https://pybind11.readthedocs.io/)
- [Google Benchmark user guide](https://github.com/google/benchmark/blob/main/docs/user_guide.md)
- EMBRAPA Hortaliças — Boletins técnicos de tomaticultura
- CONAB — Série histórica de produção de tomate por microrregião

-----

tomato-harvest-sdk — SDK standalone de estimativa de colheita.
Desenvolvido por Fragatec. Licença a definir.
