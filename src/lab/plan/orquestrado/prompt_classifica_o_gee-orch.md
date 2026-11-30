# Plan-Orchestrate Result

**Plan**: `ee-Lab/src/lab/plan/prompt_classifica_o_gee.md`  
**Steps**: 8  
**Scope**: all  
**Emitted**: 8 · **Blocked**: 0

## Steps overview

| # | Title | Tags | Command | Status |
|---|---|---|---|---|
| 1 | Inicialização de parâmetros gerais | impl | `/orch-add-feature` | emitted |
| 2 | Imagem e variáveis preditoras | impl | `/orch-add-feature` | emitted |
| 3 | Rótulos probabilísticos do Dynamic World | impl | `/orch-add-feature` | emitted |
| 4 | Separação espacial treino/validação | impl | `/orch-add-feature` | emitted |
| 5 | Rasterização e amostragem independente | impl | `/orch-add-feature` | emitted |
| 6 | Treinamento Random Forest | impl | `/orch-add-feature` | emitted |
| 7 | Classificação e visualização do mapa | impl | `/orch-add-feature` | emitted |
| 8 | Avaliação e exportação dos resultados | impl | `/orch-add-feature` | emitted |

---

## Step 1 — Inicialização de parâmetros gerais

**Intent**: Definir ROI, período, quantidade de amostras, propriedade de classe, limiar de probabilidade, proporção treino/validação, escala, semente e a legenda das seis classes.
**Tags**: impl
**Command rationale**: Esta etapa implementa a configuração inicial reutilizada pelo restante do fluxo.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-1] Defina no script de classificação os parâmetros globais de ROI, período, amostras por classe, propriedade landcover, limiar de probabilidade, proporção treino/validação, escala e seed; inclua nomes e paleta para as seis classes previstas. Acceptance: constantes ficam centralizadas; classes 1–6 têm nomes e cores consistentes; parâmetros são reutilizados sem duplicação nos passos seguintes."
```

## Step 2 — Imagem e variáveis preditoras
utilizar classes e métodos de ferramenta disponíveis no repository_ee.py sempre que disponivel e possivel.

**Intent**: Carregar a imagem `preditores_palmas` do asset do gee, determinar a ROI(image.geomtry) a partir da geometria e selecionar explicitamente preditores de Fourier e índices disponíveis.
**Tags**: impl
**Command rationale**: Esta etapa adiciona ao script a preparação da imagem de entrada e do conjunto de atributos.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-2] Carregue projects/lateral-spirit-514212-j0/assets/preditores_araguaina, derive ROI de image.geometry(), recorte a imagem e selecione explicitamente BANDAS_PREDITORAS entre as bandas de Fourier e índices realmente presentes no asset. Acceptance: o código não depende de bandas presumidas sem checagem; imagem e lista de preditores são compartilhadas pelos passos de treino e classificação; valores nulos são tratados sem preencher áreas inválidas com rótulos."
```

## Step 3 — Rótulos probabilísticos do Dynamic World

**Intent**: Gerar rótulos de seis classes a partir das probabilidades temporais do Dynamic World, incluindo o percentil 80 de `crops`, e construir grade de blocos na ROI.
**Tags**: impl
**Command rationale**: A etapa cria a fonte de rótulos probabilísticos e os polígonos necessários para a separação espacial.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-3] Implemente os rótulos do Dynamic World filtrando ROI e período da imagem; agregue crops, grass, trees, water, built e classes auxiliares, usando percentil 80 para crops. Atribua classes 1–5 somente ao maior valor acima do limiar e classe 6 a outros/incertos; gere grade regular com coveringGrid. Acceptance: rótulos são mutuamente exclusivos; pixel sem classe principal recebe 6; grade cobre a ROI."
```

## Step 4 — Separação espacial treino/validação

**Intent**: Separar polígonos da grade em conjuntos independentes de treino e validação com sorteio reprodutível de 70/30.
**Tags**: impl
**Command rationale**: Esta etapa implementa a divisão espacial para reduzir vazamento entre pixels vizinhos.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-4] Divida os polígonos da grade do Step 3 em poligonos_treino e poligonos_validacao usando randomColumn com a seed global e proporção 70/30; mantenha cada bloco inteiro em apenas um conjunto para reduzir autocorrelação espacial entre treino e validação. Acceptance: divisão é reprodutível; conjuntos não compartilham polígonos; ambos têm feições e cobertura espacial dentro da ROI."
```

## Step 5 — Rasterização e amostragem independente

**Intent**: Mascarar os rótulos por conjunto espacial e gerar amostras estratificadas independentes, balanceadas por classe.
**Tags**: impl
**Command rationale**: Esta etapa cria os conjuntos rotulados que alimentam o treinamento e a avaliação independente.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-5] Rasterize/mascare dw_classes separadamente com poligonos_treino e poligonos_validacao; gere amostras_treino e amostras_validacao por stratifiedSample, extraindo apenas BANDAS_PREDITORAS válidas e mantendo landcover com AMOSTRAS_POR_CLASSE. Acceptance: amostras vêm de blocos disjuntos; treino e validação são gerados separadamente; classes ausentes ou nulos são detectados antes de treinar."
```

## Step 6 — Treinamento Random Forest

**Intent**: Configurar e treinar o Random Forest exclusivamente com as amostras de treino, a propriedade `landcover` e os preditores selecionados.
**Tags**: impl
**Command rationale**: Esta etapa implementa o treinamento supervisionado do modelo previsto no plano.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-6] Instancie ee.Classifier.smileRandomForest com parâmetros explícitos para árvores, variablesPerSplit, minLeafPopulation e seed; treine somente com amostras_treino, classProperty landcover e BANDAS_PREDITORAS. Acceptance: validação não participa do treino; bandas e propriedade de classe correspondem às amostras; o classificador treinado fica disponível para a etapa de classificação."
```

## Step 7 — Classificação e visualização do mapa

**Intent**: Aplicar o Random Forest à imagem completa, nomear a banda de saída e visualizar as seis classes com a paleta definida.
**Tags**: impl
**Command rationale**: Esta etapa cria o mapa temático final a partir do modelo treinado.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-7] Aplique o classificador treinado à imagem Fourier completa usando exatamente BANDAS_PREDITORAS; renomeie a saída para classification e adicione-a ao mapa com min/max, nomes e paleta das seis classes definidos no Step 1. Acceptance: imagem usa as mesmas bandas do treino; cores correspondem às classes 1–6; máscara de pixels sem dados é preservada."
```

## Step 8 — Avaliação e exportação dos resultados

**Intent**: Calcular métricas de resubstituição e validação independente e apresentar opções comentadas de exportação do mapa e das métricas.
**Tags**: impl
**Command rationale**: A entrega principal é o código de avaliação e relatório; as métricas independentes devem vir apenas do conjunto de validação.

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-8] Implemente avaliação de treino por confusionMatrix, accuracy e kappa; classifique amostras_validacao e calcule matriz independente, acurácia global, kappa, producersAccuracy e consumersAccuracy. Organize a impressão e inclua exemplos comentados de exportação para Drive/Asset. Acceptance: métricas de validação usam somente amostras_validacao; treino e validação são claramente distinguidos; exportações permanecem comentadas e não iniciam tarefas automaticamente."
```

---

## Batch execution

```bash
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-1] Defina no script de classificação os parâmetros globais de ROI, período, amostras por classe, propriedade landcover, limiar de probabilidade, proporção treino/validação, escala e seed; inclua nomes e paleta para as seis classes previstas. Acceptance: constantes ficam centralizadas; classes 1–6 têm nomes e cores consistentes; parâmetros são reutilizados sem duplicação nos passos seguintes."
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-2] Carregue projects/lateral-spirit-514212-j0/assets/preditores_araguaina, derive ROI de image.geometry(), recorte a imagem e selecione explicitamente BANDAS_PREDITORAS entre as bandas de Fourier e índices realmente presentes no asset. Acceptance: o código não depende de bandas presumidas sem checagem; imagem e lista de preditores são compartilhadas pelos passos de treino e classificação; valores nulos são tratados sem preencher áreas inválidas com rótulos."
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-3] Implemente os rótulos do Dynamic World filtrando ROI e período da imagem; agregue crops, grass, trees, water, built e classes auxiliares, usando percentil 80 para crops. Atribua classes 1–5 somente ao maior valor acima do limiar e classe 6 a outros/incertos; gere grade regular com coveringGrid. Acceptance: rótulos são mutuamente exclusivos; pixel sem classe principal recebe 6; grade cobre a ROI."
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-4] Divida os polígonos da grade do Step 3 em poligonos_treino e poligonos_validacao usando randomColumn com a seed global e proporção 70/30; mantenha cada bloco inteiro em apenas um conjunto para reduzir autocorrelação espacial entre treino e validação. Acceptance: divisão é reprodutível; conjuntos não compartilham polígonos; ambos têm feições e cobertura espacial dentro da ROI."
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-5] Rasterize/mascare dw_classes separadamente com poligonos_treino e poligonos_validacao; gere amostras_treino e amostras_validacao por stratifiedSample, extraindo apenas BANDAS_PREDITORAS válidas e mantendo landcover com AMOSTRAS_POR_CLASSE. Acceptance: amostras vêm de blocos disjuntos; treino e validação são gerados separadamente; classes ausentes ou nulos são detectados antes de treinar."
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-6] Instancie ee.Classifier.smileRandomForest com parâmetros explícitos para árvores, variablesPerSplit, minLeafPopulation e seed; treine somente com amostras_treino, classProperty landcover e BANDAS_PREDITORAS. Acceptance: validação não participa do treino; bandas e propriedade de classe correspondem às amostras; o classificador treinado fica disponível para a etapa de classificação."
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-7] Aplique o classificador treinado à imagem Fourier completa usando exatamente BANDAS_PREDITORAS; renomeie a saída para classification e adicione-a ao mapa com min/max, nomes e paleta das seis classes definidos no Step 1. Acceptance: imagem usa as mesmas bandas do treino; cores correspondem às classes 1–6; máscara de pixels sem dados é preservada."
/orch-add-feature "[Plan: ee-Lab/src/lab/plan/prompt_classifica_o_gee.md#step-8] Implemente avaliação de treino por confusionMatrix, accuracy e kappa; classifique amostras_validacao e calcule matriz independente, acurácia global, kappa, producersAccuracy e consumersAccuracy. Organize a impressão e inclua exemplos comentados de exportação para Drive/Asset. Acceptance: métricas de validação usam somente amostras_validacao; treino e validação são claramente distinguidos; exportações permanecem comentadas e não iniciam tarefas automaticamente."
```
