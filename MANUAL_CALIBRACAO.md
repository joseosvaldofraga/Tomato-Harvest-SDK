# 📘 Manual de Calibração Técnica — Agricultural Harvest SDK

Este guia ensina como ajustar os perfis JSON para diferentes tipos de frutos e condições de campo.

---

## 🎨 1. Calibração de Cores (HSV)
O sistema usa o espaço de cor **HSV** (Hue, Saturation, Value) em vez de RGB, pois ele é muito mais estável sob diferentes luzes.

### Campos no JSON:
- `h_low` / `h_high`: Define a **cor** (0-180).
    - Vermelho: 0-10 e 160-180 (o vermelho "dá a volta" no círculo).
    - Laranja: 10-25.
    - Amarelo: 25-35.
    - Verde: 35-85.
- `s_low`: Define a **vibração** da cor (0-255). No campo, use entre **40 e 100**. Se estiver "pegando" muita terra/mato, aumente esse valor.
- `v_low`: Define o **brilho** (0-255). Se a foto estiver escura, diminua esse valor.

---

## ⚖️ 2. Calibração de Peso (Regressão)
O sistema calcula o peso baseado no diâmetro ($d$) usando a fórmula: $Peso = a \cdot d^3$.

### Como ajustar o `a`:
1. Pegue um fruto médio, meça o diâmetro ($d$) e o peso real ($P$).
2. Calcule: $a = P / d^3$.
3. Exemplo: Tomate de 7.5cm pesando 0.270kg.
   $a = 0.270 / (7.5^3) = 0.270 / 421.8 = 0.00064$.

---

## 📦 3. Calibração de Caixas
Para cada tipo de caixa, informe as dimensões e o volume útil (em litros).

| Tipo de Caixa | Dimensões (cm) | Volume Útil (L) |
| :--- | :--- | :--- |
| **Hortifrúti Padrão** | 56 x 36 x 31 | 49 L |
| **Caixa de Madeira (K)** | 49 x 35 x 27 | 40 L |
| **Bin Plástico Padrão** | 121 x 101 x 75 | 530 L |

---

## 🔍 4. Morfologia (Filtros)
- `min_circularity`: (0.0 a 1.0). Use **0.7** para frutos bem redondos. Se os tomates forem ovais (tipo Italiano), use **0.45**.
- `min_fruit_area_px2`: Área mínima em pixels. Evita que o sistema conte "sujeira" ou folhas pequenas. Para fotos de perto, use **500**.

---

## 📸 5. Guia para a Foto Perfeita (Dica para o Cliente)
Para o sistema funcionar com 99% de precisão, ensine seu cliente:
1. **Enquadramento:** A caixa deve ocupar quase toda a tela do celular.
2. **Ângulo:** A foto deve ser tirada de cima para baixo (**90 graus**), nunca de lado.
3. **Sombra:** Evite que a própria sombra do colhedor caia sobre a caixa.
4. **Fundo:** Tente tirar a foto com a caixa sobre uma superfície neutra (terra ou cimento), evitando mato muito verde ao redor.

---

*Manual desenvolvido pela Fragatec para o Agricultural Harvest SDK.*
