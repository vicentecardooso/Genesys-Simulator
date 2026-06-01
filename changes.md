# changes.md — Tema 12: Atualização Dinâmica do Parser

Registro incremental, fase por fase, do trabalho de tornar o parser do GenESyS
adaptativo aos plugins (Abordagem A — pipeline de regeneração).

Plano de referência: `~/.windsurf/plans/parser-function-registry-45e9d9.md`
(seção "IMPORTANTE INICIO DO PROJETO").

Branch: `2026-1` (HEAD destacado em `origin/2026-1`).

---

## Fase 1 — Baseline (CONCLUÍDA)

Objetivo: garantir que a regeneração do parser funciona e travar o comportamento
atual com testes de regressão antes de qualquer mudança.

- Instalado `flex` e `bison` no sistema (dependências da regeneração).
- Validada a regeneração manual do parser (bison/flex) — compila e executa.
- Criados testes golden de regressão das expressões atuais do parser:
  - `source/tests/unit/test_parser_baseline_plugins.cpp` — funções contribuídas
    por plugins (`nq`, `nr`, `mr`, `numset`) para travar o comportamento atual.
  - Registrado o alvo de teste em `source/tests/unit/CMakeLists.txt`.
- Ajustado `source/parser/CMakeLists.txt`:
  - `BISON_TARGET` passou a usar `COMPILE_FLAGS` (em vez de `OPTIONS`).
  - Removida chamada `add_dependencies` inválida com variáveis indefinidas.
- Suíte executada; baseline confirmado.
  - Ressalva: 3 falhas pré-existentes de indexação ND, **não relacionadas** a
    esta entrega (devem ser ignoradas conforme orientação do enunciado/plano).

---

## Fase 2 — Contrato de mudanças (CONCLUÍDA)

Objetivo: estender o contrato `ParserChangesInformation` para cobrir também as
regiões léxicas do `.ll`, e implementar a agregação de mudanças vindas de
vários plugins.

### 2a. `ParserChangesInformation` — campos léxicos

Arquivos: `source/kernel/simulator/ParserChangesInformation.{h,cpp}`

Adicionados dois campos (com getters/setters seguindo o padrão existente da
classe), pois o lexer `lexerparser.ll` possui regiões marcadas que **não**
tinham representação no contrato:

- `_lexicalRules` — `getlexicalRules()` / `setLexicalRules()`
  - Mapeia para a região `begin_Lexical_plugins ... end_Lexical_plugins` do
    `.ll` (regras léxicas de reconhecimento de tokens/funções, ex.: `[nN][qQ]`).
- `_lexicalLiterals` — `getlexicalLiterals()` / `setLexicalLiterals()`
  - Mapeia para a região `begin_LexicalLiterals_plugins ... end_LexicalLiterals_plugins`
    do `.ll` (reconhecimento de literais de data definitions, ex.: VARIABLE,
    FORMULA, QUEUE).

Campos antigos preservados (compatibilidade): `includes`, `tokens`, `typeObjs`,
`expressions`, `expressionProductions`, `assignments`, `functionProdutions`.

Mapeamento contrato → marcadores do parser:

| Campo                   | Arquivo | Marcador                          |
| ----------------------- | ------- | --------------------------------- |
| includes                | .yy/.ll | begin_Includes_plugins            |
| tokens                  | .yy     | begin_Tokens_plugins              |
| typeObjs                | .yy     | begin_TypeObj_plugins             |
| expressions             | .yy     | begin_Expression_plugins          |
| expressionProductions   | .yy     | begin_ExpressionProdution_plugins |
| assignments             | .yy     | begin_Assignment_plugins          |
| functionProdutions      | .yy     | begin_FunctionProdution_plugins   |
| lexicalRules (novo)     | .ll     | begin_Lexical_plugins             |
| lexicalLiterals (novo)  | .ll     | begin_LexicalLiterals_plugins     |

### 2b. `ParserManager::aggregateChanges()`

Arquivos: `source/kernel/simulator/ParserManager.{h,cpp}`

- Nova API pública:
  `ParserChangesInformation* aggregateChanges(const std::list<ParserChangesInformation*>& changesList);`
  - Recebe os fragmentos de mudança de **vários plugins** e produz um único
    `ParserChangesInformation` agregado (alocado no heap; a posse é do chamador).
  - Agrega por categoria (uma categoria por campo do contrato).
- Helper privado `static std::string _mergeFragments(const std::list<std::string>&)`:
  - Ignora fragmentos vazios.
  - **Deduplica** fragmentos idênticos (tratamento de conflito/duplicata quando
    múltiplas instâncias do mesmo tipo de plugin contribuem o mesmo trecho).
  - Preserva a ordem de inserção e junta os fragmentos com `"\n"`.
- Entradas `nullptr` na lista são ignoradas com segurança.

Nota de escopo: a coleta a partir das instâncias reais de plugins
(`_getParserChangesInformation()` via `PluginManager`/modelo) será conectada nas
fases seguintes (Injeção/Demo). Nesta fase, `aggregateChanges()` é a lógica de
agregação multi-plugin, testável isoladamente.

### 2c. Testes

Arquivo: `source/tests/unit/test_support_parsermanager.cpp`

Adicionados testes:
- `ParserChangesInformationClassTest.LexicalFieldsDefaultToEmptyAndRoundTrip`
- `SupportParserManagerClassTest.AggregateChangesOnEmptyListReturnsEmptyBundle`
- `SupportParserManagerClassTest.AggregateChangesMergesFragmentsFromMultiplePlugins`
- `SupportParserManagerClassTest.AggregateChangesDeduplicatesIdenticalFragments`
- `SupportParserManagerClassTest.AggregateChangesSkipsNullAndEmptyEntries`

### 2d. Validação

```
cmake --preset tests-kernel-unit
cmake --build build/tests-kernel-unit --target genesys_test_support_parsermanager
./build/tests-kernel-unit/source/tests/unit/genesys_test_support_parsermanager
```

Resultado: **7/7 testes passaram** (2 pré-existentes + 5 novos).

---

## Fase 3 — Injeção (CONCLUÍDA)

Objetivo: localizar os marcadores `begin_X_plugins`/`end_X_plugins` nos arquivos
base e inserir os blocos agregados nas regiões corretas, gerando o conteúdo dos
novos `.yy`/`.ll`.

### 3a. Helpers de injeção

Arquivos: `source/kernel/simulator/ParserManager.{h,cpp}`

- `std::string injectBisonChanges(const std::string& baseBisonContent, ParserChangesInformation* changes)`
  - Injeta cada categoria na sua região do `.yy`: includes, tokens, typeObjs,
    expressions, expressionProductions, assignments, functionProdutions.
- `std::string injectFlexChanges(const std::string& baseFlexContent, ParserChangesInformation* changes)`
  - Injeta no `.ll`: includes, lexicalRules (`Lexical_plugins`),
    lexicalLiterals (`LexicalLiterals_plugins`).
- Helper privado `static std::string _injectBeforeMarker(content, endMarkerToken, block)`
  - Localiza a linha que contém o token `end_X_plugins` e insere o bloco
    **imediatamente antes** dessa linha (decisão do plano: preservar os blocos
    hardcoded existentes de Queue/Resource/etc.).
  - Robusto a estilos de comentário diferentes entre `.yy` e `.ll` (busca pelo
    substring do marcador, não pelo comentário completo).
  - Bloco vazio ou marcador ausente → conteúdo retornado inalterado (no-op
    seguro); `changes == nullptr` também retorna o conteúdo base.

Observação sobre desambiguação de marcadores: os tokens `end_Expression_plugins`
vs `end_ExpressionProdution_plugins` e `end_Lexical_plugins` vs
`end_LexicalLiterals_plugins` **não** são substrings um do outro, então
`find()` seleciona sempre a região correta.

### 3b. Testes

Arquivo: `source/tests/unit/test_support_parsermanager.cpp`

Adicionados 6 testes (com bases sintéticas `.yy`/`.ll` contendo todos os
marcadores):
- `InjectBisonChangesPlacesBlocksInCorrectRegions`
- `InjectBisonChangesPreservesExistingHardcodedRules`
- `InjectFlexChangesPlacesLexicalBlocksInCorrectRegions`
- `InjectFlexChangesDoesNotConfuseLexicalAndLexicalLiterals`
- `InjectChangesWithNullOrEmptyLeavesContentUnchanged`
- `InjectBisonChangesIgnoresMissingMarkers`

### 3c. Validação

```
cmake --build build/tests-kernel-unit --target genesys_test_support_parsermanager
./build/tests-kernel-unit/source/tests/unit/genesys_test_support_parsermanager
```

Resultado: **13/13 testes passaram** (7 anteriores + 6 novos).

---

## Próximas fases (pendentes)

4. **Geração + compilação** — invocar bison/flex; compilar `.so` (C++23 + `-I`);
   preencher `GenerateNewParserResult`; testes de falha com executor mockado.
5. **Carga dinâmica** — factory `extern "C"`; `connectNewParser` com
   `dlopen`/`dlsym`/troca/rollback; exportação de símbolos (`-rdynamic`).
6. **Demo ao vivo** — plugin demo declara função nova; gerar+compilar+conectar;
   expressão usando a função nova avaliada corretamente.
7. **Robustez** — tratamento de erros de geração/compilação/conexão; comparação
   gramática/léxico antes×depois; cenários de falha deliberada.
