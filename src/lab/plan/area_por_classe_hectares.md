# Plano de execução: área de cobertura em hectares por classe

## Objetivo

Calcular, apresentar e exportar a área classificada em hectares para cada classe da imagem Random Forest produzida pelo `src/lab/base/classification-v6-sazonality.ipynb` e visualizar o resultado em `src/lab/base/mapaoverview.ipynb`.

O cálculo deve somar a área dos pixels da banda `landcover` dentro da região de estudo. A imagem classificada, e não os polígonos de validação ou as amostras de treino, é a fonte para estimar a área de cada classe.

## Escopo

- Reutilizar o asset da classificação já exportada, se ele corresponder à versão analisada; caso contrário, usar `classificacao_rf` antes do export.
- Usar os códigos e nomes de classe definidos em `classification-v6-sazonality.ipynb`:
  - 0 — Pastagem Manejada
  - 1 — Pastagem Degradada
  - 2 — Lavoura Comercial
  - 3 — Vegetação Nativa
  - 4 — Corpos d'Água
  - 5 — Área Não Vegetada
- Apresentar uma tabela de hectares por classe e um gráfico de barras.
- Oferecer exportação tabular em CSV para Google Drive, com uma linha por classe.

## Etapas

### 1. Confirmar a imagem e a região

1. Confirmar o ID do asset de classificação e verificar que a banda de classe se chama `landcover`.
2. Definir a região de cálculo explicitamente. Por padrão, usar `aoi` derivada da imagem de classificação, garantindo que área fora da imagem não seja contada.
3. Confirmar que a imagem representa a versão e o período de interesse antes de interpretar os hectares como situação de referência.

### 2. Calcular a área por classe no Earth Engine

1. Criar uma imagem com `ee.Image.pixelArea()` convertida de m² para hectares (`divide(10_000)`).
2. Combinar a banda de área com a banda `landcover` da classificação.
3. Aplicar `ee.Reducer.sum().group(...)` dentro da região definida, agrupando pelo código da classe.
4. Usar escala/projeção compatíveis com a imagem classificada (a escala nominal do produto é 30 m) e definir `maxPixels` e `tileScale` adequados.
5. Converter a resposta pequena do redutor para registros locais. Incluir classes sem pixels com área zero, para que a tabela sempre contenha os seis códigos.

### 3. Apresentar os resultados

1. Montar um `DataFrame` com as colunas `codigo_classe`, `classe` e `area_ha`.
2. Exibir os valores arredondados para leitura, preservando a precisão original no dado exportado.
3. Criar gráfico de barras com nomes das classes e paleta coerente com `PALETA_CLASSES` do notebook de classificação.
4. Informar a área total calculada, que deve corresponder à soma das áreas das classes válidas dentro da região; investigar diferença material causada por pixels mascarados ou sem classe.

### 4. Exportar CSV

1. Construir uma `ee.FeatureCollection` com uma feição por classe e propriedades de código, nome e hectares, ou exportar a tabela calculada localmente caso os resultados já tenham sido trazidos para o Python.
2. Como os registros de métricas não precisam de geometrias, preferir CSV no Google Drive via `Exports.table_to_drive` ou gravação CSV local; não exportar feições sem geometria para Asset.
3. Usar nome de arquivo versionado com período e timestamp, evitando sobrescrever resultados de execuções anteriores.
4. Registrar no CSV o asset de classificação, a banda, a escala, o período/versão e a região de referência, quando disponíveis.

### 5. Validar o resultado

1. Confirmar que as áreas são não negativas e finitas.
2. Confirmar que os códigos retornados pertencem ao conjunto de classes esperado e que as classes ausentes foram preenchidas com zero.
3. Comparar a soma das áreas por classe com a área válida da classificação na mesma região e escala.
4. Conferir visualmente se a região usada no cálculo coincide com a extensão pretendida.
5. Documentar que a área é uma estimativa derivada dos pixels classificados e pode conter erro de classificação; não é uma medição cadastral.

## Arquivos previstos

- `src/lab/base/classification-v6-sazonality.ipynb`: célula de cálculo após a criação de `classificacao_rf`, ou após carregar a imagem classificada.
- `src/lab/base/mapaoverview.ipynb`: tabela/gráfico de cobertura por classe para a imagem asset visualizada.
- `src/lab/base/repository_ee.py`: opcionalmente, função reutilizável para redução agrupada por classe, se o mesmo cálculo for necessário em mais de um notebook.

## Critérios de conclusão

- As seis classes aparecem em uma tabela com hectares, inclusive classes sem pixels (0 ha).
- O gráfico usa nomes e cores coerentes com o mapa de classificação.
- A área é calculada com `pixelArea()` e reduzida dentro da região documentada.
- O CSV pode ser exportado sem erro de geometria nula e identifica a imagem/versão usada.
- O notebook explica a escala, a região e que os hectares refletem a classificação, não os polígonos de validação.
