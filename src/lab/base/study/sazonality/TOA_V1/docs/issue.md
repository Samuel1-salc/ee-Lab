## Contexto
Durante a geração do cubo de preditores utilizando regressão linear de Fourier (série harmônica), observamos uma diferença significativa na qualidade visual e na consistência dos dados entre o produto gerado a partir do **Landsat L2 (Surface Reflectance)** e o gerado com **Landsat TOA (Top of Atmosphere)**.

Antes de utilizar o cubo L2 nas próximas etapas do pipeline, precisamos validar sua integridade e mapear a origem dessa divergência.

## Objetivo
Validar a qualidade do cubo de preditores gerado na coleção Landsat L2 e diagnosticar a causa raiz da diferença em relação ao cubo gerado com dados TOA.

## Entregáveis e Critérios de Aceite

- [ ] **Validação visual e estatística (Landsat L2):** Inspecionar amostras do cubo L2 para verificar a presença de artefatos, ruídos, valores anômalos (`NaN`/outliers) e confirmar se os coeficientes gerados estão íntegros para uso.
- [ ] **Comparativo direto (TOA vs. L2):** Comparar os dois cubos na mesma região e janela temporal, mapeando onde as diferenças são mais críticas (ex.: áreas com nuvens, corpos d'água, floresta densa ou bordas de cena).
- [ ] **Diagnóstico da causa raiz:** Identificar e documentar o motivo técnico da discrepância entre as coleções (ex.: efeito da correção atmosférica no L2, comportamento da máscara de nuvens/sombras `QA_PIXEL`, aplicação de *scale factors/offsets* ou falhas na série temporal afetando o ajuste harmônico).
- [ ] **Parecer e evidências:** Publicar nos comentários desta issue os comparativos visuais/estatísticos e concluir se o cubo L2 está aprovado ou se demanda ajustes no pré-processamento.

Validade matemática descrita no GEMINI:



## Diagnóstico: O que está causando overfitting e ruído no L2

### 1. Ausência de corte mínimo de observações ($N$) e colinearidade sazonal
Seu modelo ajusta 6 parâmetros (`constant`, `t`, `cos_1`, `cos_2`, `sen_1`, `sen_2`). Em Araguaçu, o período chuvoso (outubro a abril) concentra muita cobertura de nuvens. 

Como o L2 mascara nuvens finas (*cirrus*) e aerossóis com mais rigor que o TOA, muitos pixels ficam com $N \le 8$ cenas válidas — ou com todas as cenas concentradas apenas na seca. Com poucos pontos ou sem amostragem na estação chuvosa, a matriz da regressão fica mal-condicionada e o 2º harmônico (`cos_2`, `sen_2`) sofre *overfitting*, gerando picos absurdos de amplitude onde não há dado.

### 2. Sensibilidade do OLS (`linearRegression`) a outliers
O `ee.Reducer.linearRegression` usa mínimos quadrados ordinários (OLS). Basta **1 cena L2** com borda de nuvem não mascarada ou sobrecorreção atmosférica para puxar a curva senoidal inteira. Trocar para `ee.Reducer.robustLinearRegression` (IRLS) reduz drasticamente o peso de cenas anômalas sem precisar descartar o pixel.

### 3. Estouro de escala no `hsvToRgb()` e contaminação dos preditores
Em `compute_seasonality_rgb`, `magnitude` é multiplicado por `5` e `val` por `1.5` sem `.clamp(0, 1)`. No espaço HSV do Earth Engine, valores de saturação ou brilho acima de `1.0` causam distorção visual severa na imagem RGB. Além disso, `preditores` está puxando `magnitude` e `val` já multiplicados pelos fatores visuais em vez dos coeficientes físicos puros.

### 4. Bugs pontuais de configuração
* **`addNdvi`:** Está fixo em `['B5', 'B4']` (TOA); no L2 precisa ser `['SR_B5', 'SR_B4']` e sanitizado no intervalo `[-1, 1]`.
* **`Export_preditores_to_drive`:** Está sem `scale=30` (o GEE exporta em 1000 m por padrão quando omitido) e usa `region=aoi` enquanto os demais usam `aoi.bounds()`.



O diagnóstico do Gemini está parcialmente correto, mas mistura o pipeline L2 com o notebook TOA. O documento analisado é [issue.md](/media/samuel/LinuxData/projetos/laboratorioEarthEngine/ee-Lab/src/lab/base/study/sazonality/TOA_V1/docs/issue.md), enquanto o código L2 está em [sazonality_L2.ipynb](/media/samuel/LinuxData/projetos/laboratorioEarthEngine/ee-Lab/src/lab/base/study/sazonality/L2_V1/sazonality_L2.ipynb).

### Avaliação dos pontos do Gemini

| Diagnóstico | Avaliação |
|---|---|
| Poucas observações e colinearidade | Plausível, mas não comprovado. O código não calcula `N` por pixel. O valor “N ≤ 8” precisa ser medido. A regressão possui seis parâmetros; com poucos pontos ou observações concentradas na seca, o segundo harmônico pode ficar instável. |
| OLS sensível a outliers | Correto. `linearRegression` usa mínimos quadrados ordinários. `robustLinearRegression` pode ajudar, mas não corrige falta de observações nem uma máscara inadequada. |
| Estouro no `hsvToRgb()` | Correto para o TOA `v2`. `magnitude × 5` e `val × 1.5` podem sair de `[0, 1]`, intervalo esperado pelo HSV. Isso afeta a visualização e os preditores derivados, mas não altera os coeficientes da regressão já calculados. ([documentação HSV](https://developers.google.com/earth-engine/apidocs/ee-image-hsvtorgb)) |
| `addNdvi` usando B5/B4 no L2 | Incorreto para o código atual. O notebook L2 já usa `SR_B5` e `SR_B4`. No notebook TOA, `B5` e `B4` são justamente as bandas corretas. A coleção L2 usa fator `2.75e-5` e offset `-0.2`, conforme o catálogo oficial. ([catálogo Landsat L2](https://developers.google.com/earth-engine/datasets/catalog/LANDSAT_LC08_C02_T1_L2/)) |
| Exportação sem `scale=30` | Incorreto neste repositório. Embora o Earth Engine puro use 1000 m como padrão, `Exports.image_to_drive()` define `scale=30` internamente em [repository_ee.py](/media/samuel/LinuxData/projetos/laboratorioEarthEngine/ee-Lab/src/lab/base/repository_ee.py:927). Usar `aoi` em vez de `aoi.bounds()` altera apenas a geometria de recorte, não a resolução. ([padrão do Earth Engine](https://developers.google.com/earth-engine/apidocs/export-image-todrive)) |

### Causa importante que o Gemini não apontou

Há uma diferença relevante no pipeline L2:

1. O código aplica o offset de reflectância:

```python
SR = DN * 0.0000275 - 0.2
```

2. Depois calcula:

```python
image.normalizedDifference(["SR_B5", "SR_B4"])
```

O Earth Engine mascara automaticamente pixels em que qualquer banda de entrada do `normalizedDifference()` é negativa. ([documentação `normalizedDifference`](https://developers.google.com/earth-engine/apidocs/ee-image-normalizeddifference))

Isso pode eliminar observações adicionais no L2, especialmente em água, sombras, áreas escuras e pixels de baixa reflectância. Portanto, a divergência L2–TOA pode estar sendo causada não apenas por nuvens, mas também por uma máscara implícita introduzida no cálculo do NDVI.

Para diagnosticar corretamente, o NDVI L2 deveria ser calculado com `expression()` e uma máscara explícita para denominador válido, em vez de depender do comportamento automático de `normalizedDifference()`.

### Outro ponto confirmado

No `sazonality_v2.ipynb`, a tarefa de exportação para asset é criada, mas não iniciada:

```python
task_preditores = Exports.image_to_assets(...)
```

Não há `task_preditores.start()`. A exportação para Drive é iniciada, mas o asset `landsat8_preditores_harmonicos` não é gerado por essa célula.

### Parecer final

O Gemini acertou ao destacar:

- falta de controle mínimo de observações;
- sensibilidade do OLS;
- problema de escala no HSV.

Mas errou ou generalizou em:

- afirmar que o L2 usa `B5/B4`;
- atribuir a diferença a uma máscara L2 mais rigorosa, pois o repositório usa essencialmente a mesma máscara `QA_PIXEL` para TOA e L2;
- afirmar que a exportação está em 1000 m.

Minha hipótese mais forte para a diferença visual L2–TOA é a combinação de:

1. máscara implícita de pixels negativos no `normalizedDifference()` do L2;
2. menor quantidade e pior distribuição temporal de observações válidas;
3. efeito da correção atmosférica;
4. instabilidade do segundo harmônico em pixels com baixa cobertura temporal.

O próximo teste decisivo é comparar, no L2, `NDVI` calculado com `normalizedDifference()` contra o mesmo NDVI calculado com `expression()`, além de mapear `harmonic_landsat.select("NDVI").count()` antes da regressão.