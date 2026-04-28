# 🍅🍊 Agricultural Harvest SDK

**Multi-fruit high-performance engine for tomato and orange volume and weight estimation.**

O **Agricultural Harvest SDK** é um motor de visão computacional de baixa latência projetado para rodar em dispositivos de borda (Edge Computing). Originalmente focado em tomates, o SDK agora suporta múltiplas culturas através de perfis dinâmicos de calibração JSON, permitindo a detecção de laranjas e outras frutas esféricas com ajustes mínimos.

---

## 🚀 Principais Diferenciais

- **Ultra-Performance:** Core escrito em C++17 com OpenCV nativo. Capaz de processar imagens 4K em menos de 15ms (>60 FPS).
- **Offline-First:** Funciona sem internet. Ideal para drones e dispositivos de campo.
- **Python Bindings:** Utilize toda a velocidade do C++ diretamente no seu script Python via `pybind11`.
- **API REST Pronta:** Inclui um wrapper FastAPI para integração imediata com aplicativos mobile e web.
- **Calibração Brasileira:** Perfis pré-configurados para as variedades mais plantadas no Brasil (Italiano, Carmem, Débora e Cereja).

---

## 🛠️ Tecnologias Utilizadas

- **C++17:** Core Engine.
- **OpenCV 4.x:** Processamento de imagem e morfologia matemática.
- **FastAPI / Uvicorn:** Interface de rede de alta velocidade.
- **Pybind11:** Ponte entre C++ e Python.
- **nlohmann/json:** Gerenciamento de perfis de calibração.
- **Google Benchmark:** Testes de latência nanométrica.

---

## 📦 Estrutura do Projeto

```text
├── bindings/python/      # Módulo nativo para Python
├── calibration/profiles/ # Configurações para Italiano, Carmem, Débora, etc.
├── examples/
│   ├── rest_wrapper/     # Servidor API FastAPI (Porta 8080)
│   └── python_script/    # Script para processamento em lote
├── include/              # API pública do SDK (C/C++)
├── src/                  # Implementação do motor (Vision & Math)
└── tests/                # Testes unitários e Benchmarks
```

---

## 🚀 Como Começar

### 1. Compilar o Core (C++)
```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

### 2. Instalar no Python
```bash
# Recomendado usar venv
python3 -m venv .venv
source .venv/bin/activate
cd bindings/python
pip install .
```

### 3. Rodar a API REST
```bash
cd examples/rest_wrapper
pip install -r requirements.txt
python app.py
```
Acesse: `http://localhost:8080/docs` para testar a detecção via navegador.

---

## 📊 Benchmark Real (Exemplo de Performance)
Rodado em hardware padrão (CPU):

| Resolução | Latência | Performance |
| :--- | :--- | :--- |
| **720p** | 9.1 ms | ~110 FPS |
| **1080p** | 12.0 ms | ~83 FPS |
| **4K** | 7.4 ms* | ~135 FPS |
*\*Com auto-resize adaptativo habilitado.*

---

## 🇧🇷 Variedades Suportadas

O SDK aceita perfis JSON customizáveis. Atualmente suporta nativamente:
- **Tomate:** Italiano, Carmem, Débora e Cereja.
- **Laranja:** Pera Rio (Laranja Lima/Pera).
- **Custom:** Fácil adaptação para Limão e Maçã via JSON.

---

## 📝 Licença
Desenvolvido por **Fragatec** para modernizar a agricultura de precisão.
