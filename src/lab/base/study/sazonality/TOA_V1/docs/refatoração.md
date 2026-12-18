Criei o notebook novo:

[sazonality_v3.ipynb](/media/samuel/LinuxData/projetos/laboratorioEarthEngine/ee-Lab/src/lab/base/study/sazonality/TOA_V1/sazonality_v3.ipynb)

Principais correções:

- coleção `LANDSAT/LC08/C02/T1_TOA`;
- máscara explícita de nuvem, cirrus, sombra, neve e saturação;
- NDVI calculado com expressão explícita;
- mínimo de 18 observações válidas por pixel;
- mínimo de 2 observações por trimestre;
- regressão robusta configurável, com opção OLS; ([API Earth Engine](https://developers.google.com/earth-engine/apidocs/ee-reducer-robustlinearregression))
- amplitudes anual e semestral separadas;
- `RMSE`, `R²`, `N` e `SSE` no cubo;
- `magnitude` e `val` sem multiplicadores visuais arbitrários;
- `hsvToRgb()` limitado ao intervalo adequado;
- exportação em 30 m;
- tarefas de exportação desativadas por padrão (`START_EXPORTS = False`).

A sintaxe e a estrutura JSON foram validadas. A execução no Earth Engine ainda precisa ser feita em um ambiente autenticado com o pacote `ee` instalado.



No cubo, essas métricas são calculadas por pixel:

- **N (`n_obs`)**: número de observações válidas usadas naquele pixel após máscaras e cálculo do NDVI. Não é o tamanho total da coleção. Quanto maior, mais suporte há para estimar os seis parâmetros.

- **SSE (`sse`)**: soma dos erros quadráticos:

  \[
  SSE = \sum (NDVI_i - \widehat{NDVI}_i)^2
  \]

  Mede o erro total do ajuste. Quanto menor, melhor, mas cresce naturalmente quando há mais observações. Unidade: NDVI².

- **RMSE (`rmse`)**: raiz do erro quadrático médio:

  \[
  RMSE = \sqrt{\frac{SSE}{N}}
  \]

  Representa o erro típico do modelo na mesma unidade do NDVI. Quanto menor, melhor. Por exemplo, RMSE = 0,05 indica erro típico de aproximadamente 0,05 NDVI.

- **R² (`r2`)**: proporção da variação do NDVI explicada pelo modelo:

  \[
  R^2 = 1 - \frac{SSE}{SST}
  \]

  Interpretação aproximada:

  - `R² = 1`: ajuste perfeito;
  - `R² = 0`: não melhora em relação à média do NDVI;
  - `R² < 0`: ajuste pior que usar apenas a média.

Importante: R² alto com N baixo pode ser enganoso. Por isso, o cubo combina `N`, cobertura trimestral, RMSE e R². Um pixel confiável deve ter observações suficientes, distribuição temporal adequada, RMSE baixo e R² razoável.