# adpte o notebook base/classification-v6-sazonality.ipynb

Usar uma `ee.Image` já processada simplifica bastante o fluxo: ela entra diretamente no lugar do `feature_space`, e a `aoi` vem da própria geometria dela.

Abaixo está o roteiro adaptado para **treinar com as pré-amostras** e **validar com os polígonos manuais** sobre a sua imagem de regressão linear.

### 1 e 2. Inicialização e carregamento dos preditores

```python
import ee
from repository_ee import (
    CollectionUtils,
    LocalLabels,
    MapLayers,
    Models,
    initialize_earth_engine,
)

initialize_earth_engine(use_eerepr=True)

PROJECT = "poetic-tesla-506814-e1"
IMAGE = f"projects/{PROJECT}/assets/preditores_araguacu_v3_drive-0000000000-0000000000"

# Substitua pela sua lista exata de nomes de bandas na ordem do asset
NOMES_BANDAS = ["banda_1", "banda_2", "..."]

ESCALA = 30
SEED = 42
AMOSTRAS_VALIDACAO_POR_CLASSE = 1000
PROPRIEDADE_CLASSE = "landcover"

# A imagem já processada assume o papel de feature_space
feature_space = CollectionUtils.image(IMAGE).rename(NOMES_BANDAS)
aoi = feature_space.geometry()
bandas_preditoras = feature_space.bandNames()

print("Quantidade de bandas preditoras:", bandas_preditoras.size().getInfo())
print("Bandas:", bandas_preditoras.getInfo())

```

### 3 e 4. Pré-amostras (treino) e polígonos manuais (validação)

Como os polígonos manuais serão usados **apenas para validação**, você não precisa mais fazer o split 70/30 neles. Basta padronizar o nome da coluna de classe (`pre_classe` → `landcover`) nas pré-amostras para manter o mesmo padrão nos dois conjuntos.

```python
# --- TREINO: Pré-amostras salvas no GEE ---
ASSET_PRE_AMOSTRAS = f"projects/{PROJECT}/assets/SEU_ASSET_PRE_AMOSTRAS"

pontos_treino = (
    ee.FeatureCollection(ASSET_PRE_AMOSTRAS)
    .filterBounds(aoi)
    .map(lambda f: f.set(PROPRIEDADE_CLASSE, ee.Number(f.get("pre_classe")).toInt()))
)

# --- VALIDAÇÃO: Polígonos manuais (100% dedicados à validação) ---
ASSET_FLORESTA = "projects/lateral-spirit-514212-j0/assets/tocantins_2025_RESERVA_FLORESTAL"
ASSET_AGRICULTURA = "projects/lateral-spirit-514212-j0/assets/tocantins_2025_AGRICULTURA"
ASSET_AGUA = "projects/lateral-spirit-514212-j0/assets/tocantins_2025_AGUA"

poligonos_validacao = (
    ee.FeatureCollection(ASSET_FLORESTA).map(lambda f: f.set(PROPRIEDADE_CLASSE, 0))
    .merge(ee.FeatureCollection(ASSET_AGRICULTURA).map(lambda f: f.set(PROPRIEDADE_CLASSE, 1)))
    .merge(ee.FeatureCollection(ASSET_AGUA).map(lambda f: f.set(PROPRIEDADE_CLASSE, 2)))
    .filterBounds(aoi)
)

print("Pontos de treino (pré-amostras):", Models.class_distribution(pontos_treino, PROPRIEDADE_CLASSE).getInfo())
print("Polígonos de validação:", Models.class_distribution(poligonos_validacao, PROPRIEDADE_CLASSE).getInfo())

```

### 5. Extração dos preditores (treino e validação)

* **Treino:** usa `sampleRegions()` para ler os valores da imagem de regressão exatamente nas coordenadas das pré-amostras.
* **Validação:** mantém a rasterização e o `Models.stratified_sample()` sobre os polígonos manuais.

```python
# Extração para o treino (pontos)
amostras_treino = feature_space.sampleRegions(
    collection=pontos_treino,
    properties=[PROPRIEDADE_CLASSE],
    scale=ESCALA,
    tileScale=2,
    geometries=True,
)

# Extração para a validação (polígonos manuais)
labels_validacao = LocalLabels.from_feature_collection(
    features=poligonos_validacao,
    class_property=PROPRIEDADE_CLASSE,
    geometry=aoi,
    reference_image=feature_space,
    band_name=PROPRIEDADE_CLASSE,
)

amostras_validacao = Models.stratified_sample(
    feature_space=feature_space,
    labels=labels_validacao,
    class_band=PROPRIEDADE_CLASSE,
    region=aoi,
    num_points=AMOSTRAS_VALIDACAO_POR_CLASSE,
    class_values=[0, 1, 2],
    class_points=[AMOSTRAS_VALIDACAO_POR_CLASSE] * 3,
    scale=ESCALA,
    seed=SEED,
    tile_scale=2,
    geometries=True,
)

print("Amostras finais de treino:", Models.class_distribution(amostras_treino, PROPRIEDADE_CLASSE).getInfo())
print("Amostras finais de validação:", Models.class_distribution(amostras_validacao, PROPRIEDADE_CLASSE).getInfo())

```

---

### Três detalhes para ajustar nas seções 6, 7 e 8

1. **`variables_per_split` (Seção 6):** Se a sua imagem de regressão tiver menos de 5 bandas em `NOMES_BANDAS`, reduza `"variables_per_split"` no `Models.train` (ou remova o parâmetro para usar o padrão $\sqrt{N}$).
2. **Visualização RGB (Seção 7):** Remova a linha `MapLayers.add_rgb(mapa, feature_space, "Landsat — RGB")`, pois ela provavelmente procura bandas RGB padrão do Landsat. Em vez disso, adicione uma banda da própria regressão (ex: `mapa.addLayer(feature_space.select([NOMES_BANDAS[0]]), {}, "Preditor 1")`).
3. **Alinhamento de classes:** Certifique-se de que os códigos inteiros de `pre_classe` no seu asset de pré-amostras sejam exatamente os mesmos atribuídos aos polígonos manuais (`0 = Floresta`, `1 = Agricultura`, `2 = Água`, etc.).