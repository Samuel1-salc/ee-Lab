# Prompt: Classificação Supervisionada no Google Earth Engine (Análise de Fourier + Dynamic World)

## Contexto e Objetivo
Atue como um especialista em Sensoriamento Remoto e Google Earth Engine (GEE). Preciso criar um script completo, modular e bem comentado para classificação supervisionada de uso e cobertura da terra, seguindo rigorosamente a estrutura de etapas do fluxo `classification-v3`.

O objetivo principal é classificar uma imagem sintética derivada de séries temporais com **Análise Harmônica (Fourier)**, utilizando amostras automáticas baseadas nas bandas de probabilidade do dataset **Dynamic World V1** (`GOOGLE/DYNAMICWORLD/V1`).

---

## Regras de Negócio e Classes Alvo (`landcover`)
O modelo deve mapear exatamente **6 classes finais** a partir das probabilidades do Dynamic World:

1. **Agricultura (`1`)**: Baseada na banda `crops`.
2. **Pastagem (`2`)**: Baseada na banda `grass`.
3. **Floresta (`3`)**: Baseada na banda `trees`.
4. **Água (`4`)**: Baseada na banda `water`.
5. **Área Urbana (`5`)**: Baseada na banda `built`.
6. **Outros (`6`)**: Tudo que não atingir o limiar de alta probabilidade nas classes acima (ex: `shrub_and_scrub`, `bare`, `flooded_vegetation` ou áreas de transição/incerteza).

---

## Estrutura Obrigatória do Código (Siga esta ordem exata)

### Step 1: Inicialização de Parâmetros Gerais
* Definir constantes globais:
  * `ROI` (área de interesse) image.geometry()
  * `ANO` ou intervalo de datas
  * `AMOSTRAS_POR_CLASSE` (ex: `500` ou `1000` pontos)
  * `PROPRIEDADE_CLASSE = 'landcover'`
  * `LIMIAR_PROBABILIDADE` (ex: `0.75` ou `0.80` para garantir amostras puras)
  * `PROPORCAO_TREINO = 0.7` (70% treino / 30% validação)
  * `ESCALA = 10`
  * `SEED = 42`
* Definir o dicionário de nomes e paleta de cores das 6 classes.

### Step 2: Imagem e Variáveis Preditoras (Série Temporal + Fourier)
image a ser carregada : ASSET_SAZONALITY = f"projects/{PROJECT}/assets/preditores_araguaina"
PROJECT = "lateral-spirit-514212-j0"
* Carregar (ou simular o carregamento) da imagem de entrada já processada com métricas de série temporal e coeficientes de Fourier (ex: amplitudes, fases, termos cosseno/seno, além de índices espectrais como NDVI/EVI médios ou sazonais).
* Garantir que a imagem esteja recortada para a `ROI` e selecionar explicitamente a lista de `BANDAS_PREDITORAS` que entrarão no modelo.

### Step 3: Carregamento e Rotulagem das Amostras Probabilísticas (Dynamic World)
* Filtrar a coleção `GOOGLE/DYNAMICWORLD/V1` para a `ROI` e período correspondente à imagem de Fourier.
* Calcular a mediana (ou percentil/média) temporal das bandas de probabilidade (`crops`, `grass`, `trees`, `water`, `built`, `shrub_and_scrub`, `bare`).
* Criar uma imagem de rótulos de referência (`dw_classes`) aplicando regras condicionais (`ee.Image.where` ou expressões lógicas):
  * Atribuir classes `1` a `5` apenas onde a probabilidade da respectiva banda for maior ou igual ao `LIMIAR_PROBABILIDADE` (e maior que as demais).
  * Atribuir classe `6` (*Outros*) onde as bandas `shrub_and_scrub`, `bare` ou `flooded_vegetation` tiverem alta probabilidade, ou onde nenhuma das 5 classes principais atingir o limiar mínimo.
* Gerar uma grade espacial (blocos/quadrículas regulares sobre a `ROI` usando `coveringGrid`) para funcionar como "polígonos de amostragem".

-- importante : adicione as alterações especificadas pela DICA EXTRA.

### Step 4: Separação Espacial de Treinamento e Validação
* Para evitar autocorrelação espacial (vazamento de dados entre pixels vizinhos), dividir os polígonos da grade gerada no **Step 3** em dois conjuntos independentes: `poligonos_treino` (70%) e `poligonos_validacao` (30%) usando coluna aleatória (`randomColumn`) e a `SEED`.

### Step 5: Rasterização e Amostragem Independente
* Recortar/mascarar a imagem de rótulos do Dynamic World (`dw_classes`) separadamente pelos `poligonos_treino` e `poligonos_validacao`.
* Executar `.stratifiedSample()` de forma totalmente independente para gerar `amostras_treino` e `amostras_validacao`, extraindo os valores das `BANDAS_PREDITORAS` da imagem de Fourier e mantendo a propriedade `landcover` com `AMOSTRAS_POR_CLASSE` balanceadas.

### Step 6: Treinamento (Random Forest)
* Instanciar o classificador `ee.Classifier.smileRandomForest` (configurando `numberOfTrees`, ex: `100` a `200`, `variablesPerSplit`, `minLeafPopulation` e `seed`).
* Treinar o modelo usando `amostras_treino`, a propriedade `landcover` e as `BANDAS_PREDITORAS`.

### Step 7: Classificação da Imagem
* Aplicar o classificador treinado sobre a imagem de Fourier completa (`BANDAS_PREDITORAS`).
* Renomear a banda de saída para `classification` e adicionar ao mapa com a paleta de cores definida no **Step 1**.

### Step 8: Avaliação do Treinamento e Validação Independente
* **Avaliação de Treino (Resubstituição):** Calcular matriz de confusão (`confusionMatrix()`), Acurácia Global (`accuracy()`) e Índice Kappa (`kappa()`) sobre `amostras_treino`.
* **Validação Independente:** Classificar `amostras_validacao`, gerar a matriz de confusão independente, Acurácia Global, Kappa, Acurácia do Produtor (`producersAccuracy()`) e Acurácia do Consumidor (`consumersAccuracy()`).
* Imprimir os resultados de forma organizada no console (ou terminal) e incluir código comentado para exportar o mapa classificado e as métricas para o Google Drive/Asset.

---

## Requisitos Técnicos Adicionais
* Escreva o código em **[INSIRA AQUI: JavaScript (Code Editor GEE) ou Python (geemap/ee)]**.
* Trate possíveis valores nulos (`unmask` ou remoção de `null` nas amostras) para evitar erros de execução no `smileRandomForest`.
* Separe claramente cada Step com comentários visuais em bloco.

---

> 💡 **Dica Extra (Fourier + Dynamic World):**
> Como você está usando Análise de Fourier especificamente para separar **Agricultura (`crops`)** de **Pastagem (`grass`)**, um cuidado importante no **Step 3** é:
> * A agricultura tem ciclos muito marcados (plantio, pico vegetativo, colheita/solo exposto), o que gera alta amplitude nos harmônicos de 1ª e 2ª ordem de Fourier.
> * No Dynamic World, uma área agrícola recém-colhida pode aparecer temporariamente como `bare` (solo exposto) ou `grass`. Por isso, ao calcular a estatística temporal das probabilidades no **Step 3**, vale a pena usar o **percentil 75 ou 80** (`ee.Reducer.percentile([80])`) especificamente para a banda `crops` ao longo do ano safra, garantindo que a lavoura seja capturada no momento em que estava ativa no campo.