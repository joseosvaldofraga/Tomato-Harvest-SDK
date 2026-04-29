# 🚜 Agricultural Harvest SDK (Professional Edition)

**O motor de visão computacional definitivo para a agricultura de precisão brasileira.**

Este SDK foi desenvolvido em C++ de alta performance para detecção, contagem e estimativa volumétrica de frutos (Tomates e Laranjas) em tempo real. Projetado para funcionar desde o campo até o centro de distribuição.

---

## 🌟 Principais Funcionalidades

### 🔴 Motor Multicor (Mixed Maturity)
Detecta simultaneamente frutos em diferentes estágios de maturação (Verdes, Amarelos e Vermelhos) na mesma imagem. Essencial para colheitas de tomates Longa Vida.

### 📦 Inteligência de Logística (Crate-Aware)
O sistema reconhece recipientes padrão e calibra a escala automaticamente:
- **Caixas Hortifrúti (56x36):** Estimativa volumétrica de carga cheia.
- **Bins Industriais (530L):** Cálculo de toneladas para grandes produtores.
- **Calibração por Objeto:** Usa a largura da caixa como régua absoluta para precisão milimétrica.

### 🍎 Suporte Multivariedade
Perfis pré-configurados para:
- Tomates: Italiano, Carmem (Longa Vida), Débora, Cereja.
- Citrus: Laranja Pera Rio.

---

## 🛠️ Arquitetura Técnica

- **Core:** C++17 com OpenCV 4.x (Performance extrema).
- **Bindings:** Python via Pybind11 (Facilidade de integração).
- **API:** REST Wrapper com FastAPI e Uvicorn.
- **Processamento:** Suporte a Watershed (segmentação de pencas) e Transformada de Distância.

---

## 🚀 Como Iniciar

1. **Instale as dependências:**
   ```bash
   pip install fastapi uvicorn opencv-python numpy
   ```

2. **Compile e Instale o SDK:**
   ```bash
   cd bindings/python
   pip install .
   ```

3. **Inicie o Servidor:**
   ```bash
   python app.py
   ```

---

## 📘 Documentação Adicional
- [Manual de Calibração Técnica](MANUAL_CALIBRACAO.md) - Guia para criar novos perfis de frutas.
- [Exemplos de API](examples/rest_wrapper/) - Como integrar com seu aplicativo móvel.

---
*Desenvolvido por Fragatec — Tecnologia para o Campo.*
