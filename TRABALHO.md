## Tema 12 — Mecanismo de Atualização Dinâmica do Parser no GenESyS

Neste trabalho, o objetivo é **consolidar e tornar funcional o mecanismo de atualização dinâmica do parser do GenESyS**, de modo que a gramática reconhecida pelo simulador passe a se adaptar automaticamente aos plugins carregados em tempo de execução. A ideia central é que o parser do GenESyS não seja uma gramática fixa e fechada, mas sim uma gramática **extensível por plugins**.

Em termos conceituais, sempre que um novo plugin for conectado ao GenESyS, ele poderá introduzir:

*   novos **includes** necessários ao parser;
*   novos **tokens léxicos**;
*   novos **tipos semânticos**;
*   novas **produções sintáticas**;
*   novas **funções** que possam ser usadas em expressões do modelo;
*   novas **formas de atribuição** ou acesso a elementos do modelo.

Depois que essas mudanças forem declaradas pelo plugin, o GenESyS deverá ser capaz de:

1.  coletar as mudanças desejadas por todos os plugins relevantes;
2.  inserir essas mudanças nos arquivos-base do parser, em regiões próprias já reservadas para isso;
3.  regenerar o parser com Flex/Bison;
4.  compilar a nova versão do parser;
5.  carregar dinamicamente o novo parser para substituir o anterior.

### 1\. O problema que este tema resolve

O parser do GenESyS já reconhece uma gramática básica de expressões, incluindo:

*   operações aritméticas;
*   operações lógicas e relacionais;
*   funções trigonométricas e matemáticas;
*   distribuições probabilísticas;
*   acesso a atributos de entidades;
*   acesso a contadores e estatísticas;
*   acesso a
    
    SimulationResponse
    
    e
    
    SimulationControl
    
    .

Entretanto, o GenESyS é um simulador baseado em plugins. Isso significa que, quando novos elementos de modelo são inseridos — por exemplo filas, recursos, conjuntos, variáveis ou novos componentes de domínio — o parser também precisa ser estendido para reconhecer funções, nomes, tokens e regras sintáticas associadas a esses elementos.

Exemplos típicos:

*   ao inserir um plugin de **fila**, funções como número de elementos da fila, primeiro elemento, soma de atributos na fila etc. devem passar a existir no parser;
*   ao inserir um plugin de **recurso**, funções relacionadas a capacidade, ocupação, estado e falha do recurso devem passar a existir no parser;
*   ao inserir novos plugins, novas categorias de símbolos podem precisar ser reconhecidas lexical e sintaticamente.

Portanto, este tema trata de um ponto central da arquitetura do GenESyS: **como tornar o parser adaptativo ao ecossistema de plugins**.

### 2\. O que já existe no repositório

O GenESyS já possui uma base bastante clara para esse mecanismo. Os principais elementos existentes são:

*   source/kernel/simulator/ParserChangesInformation.h
    
*   source/kernel/simulator/ParserChangesInformation.cpp
    
*   source/kernel/simulator/ParserManager.h
    
*   source/kernel/simulator/ParserManager.cpp
    
*   source/kernel/simulator/ModelDataDefinition.h
    
*   source/parser/parserBisonFlex/bisonparser.yy
    
*   source/parser/parserBisonFlex/lexerparser.ll
    
*   source/parser/CMakeLists.txt
    

Isso significa que o tema **não começa do zero**. Há uma infraestrutura explícita já projetada para atualização dinâmica do parser, mas ela ainda está apenas parcialmente concluída.

### 3\. O contrato já existente para mudanças no parser

#### 3.1.

ParserChangesInformation

A classe

ParserChangesInformation

já existe e representa exatamente o pacote de modificações que um plugin deseja fazer no parser. Ela já contém campos e métodos para armazenar:

*   includes
    
*   tokens
    
*   typeObjs
    
*   expressions
    
*   expressionProductions
    
*   assignments
    
*   functionProdutions
    
    (com a grafia atual existente no código)

Em termos práticos, esta classe já define a estrutura lógica do que um plugin pode acrescentar ao parser.

#### 3.2.

\_getParserChangesInformation()

nos plugins

A própria base do kernel já prevê, em

ModelDataDefinition

, o método virtual:

*   [virtual](http://www.php.net/virtual) ParserChangesInformation\* \_getParserChangesInformation();
    

Isso é fundamental para o tema, porque significa que **qualquer plugin pode declarar programaticamente as mudanças que deseja introduzir no parser**. Em outras palavras, o contrato de extensão já existe no desenho do GenESyS.

O papel do aluno será fazer com que esse contrato deixe de ser apenas uma intenção arquitetural e passe a produzir um parser efetivamente atualizado e carregado em tempo de execução.

### 4\. O gerenciador do parser já previsto pelo kernel

#### 4.1.

ParserManager

O kernel já possui a classe

ParserManager

, que também deixa muito claro o mecanismo esperado para este tema. Ela já define:

*   a estrutura
    
    NewParser
    
    , com caminhos para os artefatos gerados do parser;
*   a estrutura
    
    GenerateNewParserResult
    
    , com resultado e mensagens de geração/compilação;
*   o método
    
    generateNewParser(ParserChangesInformation\* changes)
    
    ;
*   o método
    
    connectNewParser(NewParser newParser)
    
    .

O mais importante é que o próprio cabeçalho do

ParserManager

marca esses dois métodos com TODOs explícitos, deixando claro que o fluxo de geração e conexão dinâmica ainda precisa ser implementado.

Portanto, este tema pode ser entendido como o trabalho de transformar

ParserManager

em um gerenciador funcional de parser adaptativo.

### 5\. Como os arquivos do parser já foram preparados para isso

#### 5.1. Gramática Bison

O arquivo

source/parser/parserBisonFlex/bisonparser.yy

já contém **regiões marcadas explicitamente para inserção dinâmica**. Entre elas, aparecem blocos como:

*   begin\_Includes\_plugins
    
*   begin\_Tokens\_plugins
    
*   begin\_TypeObj\_plugins
    
*   begin\_Expression\_plugins
    
*   begin\_ExpressionProdution\_plugins
    
*   begin\_Assignment\_plugins
    
*   begin\_FunctionProdution\_plugins
    

Isso é um indício muito forte de que o arquivo foi conscientemente organizado para receber fragmentos gerados a partir dos plugins.

#### 5.2. Léxico Flex

O arquivo

source/parser/parserBisonFlex/lexerparser.ll

também já contém regiões marcadas para extensão dinâmica, como:

*   begin\_Includes\_plugins
    
*   begin\_Lexical\_plugins
    
*   begin\_LexicalLiterals\_plugins
    

Isso mostra que tanto a parte **léxica** quanto a parte **sintática/semântica** já foram preparadas para uma estratégia de inserção programática de trechos de gramática.

#### 5.3. Exemplos já embutidos no parser atual

O parser atual já contém exemplos concretos de extensões ligadas a plugins como:

*   **Queue**
*   **Resource**
*   **Variable**
*   **Formula**
*   **Set**

Esses exemplos devem ser estudados como modelo. Eles mostram exatamente o tipo de trecho que um plugin precisa injetar:

*   includes adicionais;
*   tokens adicionais;
*   regras léxicas para palavras reservadas e funções;
*   produções sintáticas;
*   trechos semânticos para buscar objetos reais do modelo e devolver valores ao parser.

### 6\. O pipeline de atualização dinâmica que o aluno deve implementar

O fluxo desejado para o mecanismo completo é aproximadamente o seguinte:

1.  o plugin é carregado ou conectado ao GenESyS;
2.  o plugin informa suas mudanças no parser por
    
    \_getParserChangesInformation()
    
    ;
3.  o GenESyS coleta as mudanças de um ou mais plugins;
4.  essas mudanças são inseridas nos arquivos-base do lexer e da gramática, nas regiões marcadas;
5.  o parser é regenerado com Flex/Bison;
6.  o parser regenerado é compilado;
7.  o novo parser é carregado dinamicamente;
8.  o parser anterior é substituído ou desconectado de forma segura;
9.  a nova gramática passa a valer para as expressões avaliadas no simulador.

Esse pipeline é exatamente o núcleo deste tema.

### 7\. O que o aluno deve estudar e implementar

#### 7.1.

ParserChangesInformation

O aluno deverá estudar cuidadosamente esta classe e confirmar que ela já consegue representar tudo o que será necessário para os plugins alterarem o parser. Se necessário, poderá refiná-la, mas sem quebrar a ideia central já presente.

Pontos a estudar:

*   organização dos campos de mudança;
*   coerência da API pública;
*   estratégia de agregação de mudanças vindas de vários plugins.

#### 7.2.

ModelDataDefinition::\_getParserChangesInformation()

O aluno deverá estudar como esse método é declarado na base do kernel e como os plugins atuais podem ou não já o sobrescrever. É muito provável que parte do trabalho envolva:

*   completar implementações concretas desse método em plugins relevantes;
*   padronizar a forma como um plugin descreve suas mudanças;
*   usar Queue/Resource/Variable/Formula como modelo para generalização do mecanismo.

#### 7.3.

ParserManager::generateNewParser(...)

Este é um dos pontos centrais do tema. O aluno deverá implementá-lo de forma funcional. Em termos práticos, ele deverá:

*   receber um conjunto de mudanças em
    
    ParserChangesInformation
    
    ;
*   ler os arquivos-base do parser;
*   localizar os marcadores de inserção;
*   inserir corretamente os blocos gerados;
*   salvar os novos arquivos intermediários;
*   invocar Flex/Bison e a compilação correspondente;
*   retornar mensagens de erro e sucesso estruturadas.

#### 7.4.

ParserManager::connectNewParser(...)

Este é o segundo ponto central do tema. O aluno deverá implementar a lógica de conexão do novo parser, o que inclui:

*   carregar a biblioteca gerada;
*   resolver símbolos necessários;
*   trocar o parser ativo do simulador de forma segura;
*   preservar ownership, ciclo de vida e rollback em caso de falha.

Este ponto exige cuidado especial, pois envolve **ligação dinâmica** e substituição de um componente central do kernel.

#### 7.5. Arquivos do parser em

source/parser/

O aluno deverá estudar:

*   source/parser/parserBisonFlex/bisonparser.yy
    
*   source/parser/parserBisonFlex/lexerparser.ll
    
*   source/parser/CMakeLists.txt
    

O arquivo de CMake do parser já mostra o fluxo de regeneração com Flex/Bison por meio da opção

GENESYS\_PARSER\_REGENERATE

. Isso significa que parte do mecanismo de build já existe, e o aluno deverá decidir como reutilizá-lo dentro do workflow dinâmico.

### 8\. Relação com Flex/Bison e compilação

O CMake do parser já prevê explicitamente a regeneração dos artefatos por Flex/Bison. Em termos práticos, isso significa que o aluno não precisa inventar do zero como o parser é gerado: essa informação já está parcialmente formalizada no build do projeto.

O trabalho do aluno será fazer a ponte entre:

*   as mudanças declaradas pelos plugins;
*   os arquivos-base do parser;
*   o processo de regeneração;
*   o carregamento do parser compilado.

### 9\. Integração com o mecanismo de compilação e ligação dinâmica

O GenESyS já possui mecanismos de compilação e ligação dinâmica em outras partes do sistema. Embora este tema esteja centrado no parser, o aluno deve estudar e avaliar o reaproveitamento de mecanismos já existentes de compilação dinâmica, especialmente para não duplicar infraestrutura desnecessariamente.

A arquitetura final pode seguir uma destas linhas:

*   o
    
    ParserManager
    
    invoca diretamente o toolchain Flex/Bison/compilador;
*   o
    
    ParserManager
    
    delega parte da compilação a uma infraestrutura já existente de compilação dinâmica;
*   uma solução híbrida, desde que fique clara e bem justificada.

### 10\. O que a solução final deve ser capaz de fazer

Ao final do trabalho, espera-se que o GenESyS seja capaz de, pelo menos:

*   coletar mudanças de parser vindas de plugins;
*   gerar uma nova versão do lexer e da gramática incorporando essas mudanças;
*   compilar a nova versão do parser;
*   carregar o novo parser sem precisar recompilar manualmente o simulador inteiro;
*   passar a reconhecer, em expressões do modelo, funções e símbolos introduzidos pelos plugins.

### 11\. Requisitos mínimos do trabalho

*   o desenvolvimento deve ocorrer sobre o código real do GenESyS no branch **2026-1**;
*   o trabalho deve partir explicitamente de
    
    ParserChangesInformation
    
    ,
    
    ParserManager
    
    e dos arquivos-base do parser;
*   o mecanismo deve tratar tanto mudanças léxicas quanto sintáticas/semânticas;
*   o processo de regeneração deve ser reproduzível e minimamente robusto a falhas;
*   o carregamento dinâmico do novo parser deve ser feito de forma segura.

### 12\. O que os testes devem demonstrar

O aluno deverá demonstrar, no mínimo:

*   que um plugin consegue declarar mudanças no parser;
*   que essas mudanças são realmente inseridas nas regiões corretas do lexer e da gramática;
*   que o parser regenerado compila corretamente;
*   que o GenESyS consegue conectar o novo parser;
*   que, após a atualização, expressões usando funções novas de plugins são reconhecidas e avaliadas corretamente;
*   que o sistema lida de forma controlada com erros de geração, compilação ou conexão.

### 13\. Estratégia recomendada de validação

Uma estratégia adequada de validação para este tema é:

1.  usar plugins já conhecidos, como Queue e Resource, como casos de teste iniciais;
2.  comparar a gramática e o lexer antes e depois da injeção das mudanças;
3.  executar expressões simples que usem funções introduzidas dinamicamente;
4.  testar cenários de falha deliberada, como erro sintático em trecho injetado ou falha de compilação.

### 14\. Entregável técnico esperado

Espera-se que o aluno entregue uma implementação que torne o parser do GenESyS **realmente adaptativo aos plugins**, permitindo que novas funções, símbolos e construções sejam adicionados ao simulador sem exigir recompilação manual de todo o sistema.

### 15\. Síntese final do que deve ser feito

Em termos objetivos, este trabalho pede ao aluno que pegue a infraestrutura já existente de extensão do parser — especialmente

ParserChangesInformation

,

ParserManager

e os marcadores de inserção nos arquivos Flex/Bison — e a transforme em um mecanismo funcional de **geração, compilação, ligação dinâmica e ativação de um novo parser**. O núcleo do trabalho está em fazer com que a gramática do GenESyS deixe de ser estática e passe a refletir, em tempo de execução, os plugins efetivamente carregados no simulador.

\--------------------------------------------------------------------------------------------

## 1\. Escopo analisado

Nova pesquisa sobre técnicas de atualização dinâmica do Parser

- - -

## 2\. Diagnóstico

A hipótese mais forte é: **não convém começar por “gramática variável em tempo de execução”**. Para o caso típico de plugins que apenas adicionam funções como

QueueLength(...)

,

ResourceUtilization(...)

,

MyPluginMetric(...)

, a solução tecnicamente mais segura é manter a gramática base estável e adicionar **extensão semântica via

FunctionRegistry

**, com resolução tardia de nome, aridade, tipos e callback.

Confirmado no código: o parser atual é baseado em Bison/Flex. O documento

PARSER\_ANALYSIS.md

declara auditoria do lexer/gramática em

source/parser/parserBisonFlex

, especificamente

bisonparser.yy

e

lexerparser.ll

. A gramática atual já tem estrutura de precedência explícita, de

logicalOr

até

primary

, e potência associativa à direita via

power: unary POWER power

.

Confirmado no código: há funções e símbolos de plugins embutidos na gramática e no lexer por tokens específicos, como

QUEUE

,

RESOURCE

,

SET

,

VARI

,

FORM

,

fNQ

,

fFIRSTINQ

,

fMR

,

fNR

,

fNUMSET

etc. O arquivo Bison mostra blocos gerados/marcados como

begin\_Tokens\_plugins

,

begin\_Expression\_plugins

,

begin\_FunctionProdution\_plugins

e ações semânticas específicas para

Queue

,

Resource

,

Set

,

Variable

e

Formula

.

Isso indica que o mecanismo atual é **sintaticamente acoplado aos plugins conhecidos**. Em outras palavras: parte do “conhecimento de plugin” está materializado como tokens, includes e produções Bison. Isso dificulta carregamento dinâmico real de funções de plugins sem regenerar/compilar parser.

### Conceitos fundamentais

| Conceito | Definição técnica | Relevância no GenESyS |
| --- | --- | --- |
| Lexer/scanner | Transforma caracteres em tokens. Flex é uma ferramenta para gerar scanners que reconhecem padrões textuais. | Hoje reconhece nomes especiais como tokens específicos. Isso dificulta funções arbitrárias de plugin. |
| Parser | Agrupa tokens conforme a gramática. Bison gera parsers LR/GLR a partir de gramáticas anotadas. | Hoje há parser Bison com ações semânticas C++ embutidas. |
| Gramática | Conjunto formal de regras sintáticas. | Define o que é expressão válida. Não deveria mudar para cada função nova. |
| AST | Representação estruturada da expressão após parsing. | Hoje o parser parece avaliar diretamente em ações semânticas; uma AST explícita facilitaria resolução tardia. |
| Interpretador/avaliador | Executa ou avalia a expressão. | Deve ser separado do parser para permitir registry e validação sem recompilar gramática. |
| Tabela de símbolos | Mapa de nomes para entidades semânticas. | Pode resolver variáveis, atributos, funções, respostas, controles e funções de plugins. |
| Resolução semântica | Verifica se nomes, tipos e aridades fazem sentido. | Deve ocorrer depois do parsing sintático. |
| Registro dinâmico de funções | Plugins registram descritores e callbacks. | Solução mais adequada para funções novas. |
| Extensão real de gramática | Adicionar novos tokens, operadores, palavras-chave ou produções. | Útil só para sintaxe realmente nova; mais perigoso e mais caro. |

- - -

## 3\. Evidências

### Evidências no GenESyS

1.  O repositório atual é CMake-centric, usa C++23, Ninja e possui opção
    
    GENESYS\_BUILD\_PARSER
    
    , além de opções para kernel, plugins, tools, GUI, web e testes.
2.  O diretório
    
    source/parser
    
    no branch
    
    WiP20261
    
    contém o parser Bison/Flex e arquivos gerados/relacionados:
    
    parserBisonFlex
    
    ,
    
    Genesys++-driver.\*
    
    ,
    
    GenesysParser.\*
    
    ,
    
    obj\_t.\*
    
    e
    
    PARSER\_ANALYSIS.md
    
    .
3.  O
    
    PARSER\_ANALYSIS.md
    
    confirma que a auditoria incidiu sobre
    
    bisonparser.yy
    
    e
    
    lexerparser.ll
    
    , e que o parser tem estrutura hierárquica de precedência por níveis explícitos.
4.  O
    
    Genesys++-driver.h/.cpp
    
    expõe
    
    parse\_file
    
    ,
    
    [parse\_str](http://www.php.net/parse_str)
    
    ,
    
    getResult
    
    ,
    
    setResult
    
    ,
    
    getModel
    
    ,
    
    getSampler
    
    , além de métodos para registrar elementos referenciados e consultar
    
    SimulationResponse
    
    /
    
    SimulationControl
    
    ; isso confirma que há um driver C++ entre parser e modelo.
5.  O parser atual ainda tem lacunas documentadas:
    
    fDISC
    
    ,
    
    fLASTINQ
    
    ,
    
    fRESSEIZES
    
    , avaliação de
    
    FORM
    
    , possíveis null-derefs em
    
    getCurrentEvent()\->getEntity()
    
    e necessidade de recontar conflitos LR.

### Referências bibliográficas e técnicas relevantes

| Referência | Tipo | Relevância |
| --- | --- | --- |
| Aho, Lam, Sethi, Ullman — _Compilers: Principles, Techniques, and Tools_, 2ª ed., 2006 | Livro clássico | Base para lexer, parser, análise semântica, tradução dirigida por sintaxe, AST e tabelas de símbolos. |
| GNU Bison Manual | Documentação técnica | Bison gera parsers LR/GLR a partir de gramáticas anotadas; relevante porque o GenESyS usa Bison/Flex. |
| Flex Manual | Documentação técnica | Flex gera scanners por reconhecimento de padrões; relevante para separar reconhecimento lexical de resolução semântica. |
| Pratt — “Top Down Operator Precedence”, 1973 | Paper clássico | Base de Pratt parsers, especialmente bons para operadores com precedência configurável. |
| Ford — “Parsing Expression Grammars”, 2004 | Paper | PEGs eliminam ambiguidade por escolha priorizada e integram léxico/sintaxe; úteis, mas implicam mudança arquitetural pesada. |
| Earley — “An Efficient Context-Free Parsing Algorithm”, 1970 | Paper | Parser geral para gramáticas livres de contexto; útil para sintaxe altamente extensível/ambígua, mas provavelmente excessivo para expressões do GenESyS. |
| Tomita — GLR parsing, 1985 | Livro/paper | GLR lida com ambiguidade e múltiplas interpretações; relevante como alternativa para gramática realmente extensível, mas pesada. |
| Bravenboer & Visser — parse table composition/extensible grammars | Pesquisa em extensibilidade sintática | Mostra complexidade de composição de gramáticas e extensão sintática modular; útil como referência, mas provavelmente além do necessário inicialmente. |
| Reis et al. — Adaptable Parsing Expression Grammars, 2014 | Paper | Propõe PEG adaptável com manipulação de regras durante parsing; relevante para extensão real de gramática, mas de alto risco arquitetural. |
| Fowler — _Domain-Specific Languages_, 2010 | Livro | Base prática para DSLs internas/externas, desenho de linguagens pequenas e trade-offs de clareza/manutenção. |
| ANTLR 4 / Parr | Ferramenta/livro | ANTLR gera parser e parse tree/visitor; relevante como alternativa técnica, mas migrar Bison/Flex para ANTLR não parece justificável agora. |

- - -

## 4\. Impacto

O impacto principal é arquitetural: o parser atual mistura **parsing**, **binding semântico** e **avaliação** em ações Bison. Isso funciona para uma linguagem fechada, mas é frágil para plugins carregados dinamicamente.

A consequência prática é que um plugin novo que queira expor uma função ao usuário provavelmente exigirá hoje alguma combinação de:

*   novo token no lexer;
*   nova produção no Bison;
*   novo include de classe de plugin;
*   nova ação semântica;
*   regeneração do parser;
*   recompilação do binário.

Esse caminho é incompatível com a ideia de plugin dinâmico real, porque a linguagem reconhecida fica congelada no parser compilado.

Para modelos existentes, a estratégia menos arriscada é preservar todas as expressões atuais e adicionar gradualmente um caminho novo:

identifier "(" optional\_argument\_list ")"

Esse caminho não precisa substituir imediatamente

fNQ(Queue1)

ou

NQ(Queue1)

. Ele pode coexistir com tokens legados até que funções internas e de plugins sejam migradas para o registry.

- - -

## 5\. Solução recomendada

### Comparação das abordagens

| Abordagem | O que resolve | Complexidade | Adequação ao GenESyS | Riscos | Recomendação |
| --- | --- | --- | --- | --- | --- |
| FunctionRegistry<br><br>dinâmico | Novas funções de plugins sem recompilar gramática | Baixa/média | Alta | Conflito de nomes, tipos, aridade, ABI de callback | **Adotar primeiro** |
| Registry dinâmico de operadores | Novos operadores infix/prefix/postfix | Alta | Média/baixa inicialmente | Precedência, associatividade, ambiguidade, compatibilidade | Adiar |
| Pratt parser extensível | Operadores dinâmicos com precedência dinâmica | Média/alta | Boa para expressão pura, ruim para migração imediata Bison | Reescrita parcial do parser | Avaliar só em fase posterior |
| Parser combinator / PEG extensível | Gramática montável em runtime | Alta | Baixa no curto prazo | Performance, debug, migração, reentrância | Não recomendado agora |
| Bison/Flex com extensão semântica | Mantém parser atual e move funções para registry | Média | **Muito alta** | Precisa alterar lexer/grammar minimamente | **Caminho conservador** |
| Gramática externa carregável | Sintaxe realmente extensível | Muito alta | Baixa | Segurança, ambiguidade, validação, tooling | Evitar |
| DSL por plugin | Mini-linguagens específicas | Média/alta | Útil para plugins complexos isolados | Fragmentação da UX, integração ruim | Usar apenas para domínios fortes |
| AST genérica + resolução tardia | Desacopla parsing de avaliação | Média/alta | Alta | Migração gradual necessária | **Adotar incrementalmente** |
| GLR/Earley | Gramáticas ambíguas/extensíveis | Alta/muito alta | Baixa para o problema principal | Custo, complexidade, diagnóstico | Não recomendado inicialmente |

### Arquitetura proposta

A arquitetura recomendada é:

Lexer  
  \-> Parser Bison/Flex estável  
      \-> AST ou ExpressionNode  
          \-> SemanticResolver  
              \-> FunctionRegistry  
                  \-> PluginFunctionDescriptor  
                  \-> PluginFunctionCallback  
          \-> ExpressionEvaluator  
              \-> RuntimeContext

Responsabilidades:

| Componente | Responsabilidade |
| --- | --- |
| Lexer | Reconhecer números, identificadores, símbolos, strings, delimitadores e operadores base. Não deve conhecer cada função de plugin. |
| Parser | Reconhecer a sintaxe estrutural: literais, variáveis, operadores base, chamada genérica de função, indexação, atribuição se mantida. |
| AST<br><br>/<br><br>ExpressionNode | Representar expressão sem avaliar imediatamente. |
| FunctionRegistry | Registrar funções internas e de plugins por nome qualificado, aridade, tipos, retorno, documentação, versão e callback. |
| PluginFunctionDescriptor | Metadados: nome público, namespace/plugin, assinatura, descrição, categoria, estabilidade, versão mínima. |
| PluginFunctionCallback | Função C++ segura chamada pelo avaliador, recebendo argumentos já avaliados e<br><br>RuntimeContext<br><br>. |
| SemanticResolver | Resolve nomes, valida aridade/tipos, produz erro claro para função ausente ou plugin ausente. |
| ExpressionEvaluator | Avalia AST no contexto de simulação, chamando callbacks registrados. |
| RuntimeContext | Encapsula<br><br>Model\*<br><br>,<br><br>Simulation\*<br><br>,<br><br>Entity\*<br><br>,<br><br>Sampler\_if\*<br><br>, trace, tempo simulado e escopo de execução. |
| PluginManager | Ao carregar plugin, chama API de registro de funções. Ao descarregar, invalida/remova funções do plugin com segurança. |

### Fluxo proposto

1. Simulador inicia.  
2. Parser base é inicializado.  
3. Funções internas são registradas no FunctionRegistry.  
4. Plugins são carregados.  
5. Cada plugin registra suas funções.  
6. Usuário escreve expressão.  
7. Lexer reconhece identificadores genéricos.  
8. Parser reconhece chamada genérica: IDENT "(" args ")".  
9. AST é construída.  
10. SemanticResolver consulta FunctionRegistry.  
11. Nome, aridade, tipos, plugin e versão são validados.  
12. ExpressionEvaluator avalia a AST durante a simulação.  
13. Callback recebe RuntimeContext e argumentos já avaliados.  
14. Erros são reportados com mensagem rastreável.

- - -

## 6\. Patch sugerido

Não recomendo patch executável neste momento, porque o prompt anexado explicitamente pede **não implementar código ainda**.

O “patch” correto agora é um patch arquitetural incremental, a ser transformado em código depois de uma inspeção local completa:

Fase 1 — Inventário e testes de regressão  
\- Mapear todas as funções hoje reconhecidas por tokens Bison/Flex.  
\- Criar testes de expressão para funções matemáticas, probabilidade, Queue, Resource, Set, Variable, Formula.  
\- Registrar comportamento atual, inclusive bugs conhecidos, antes de refatorar.  
  
Fase 2 — Introduzir FunctionRegistry sem mudar gramática pública  
\- Criar FunctionRegistry no parser/kernel, sem acoplar a plugins concretos.  
\- Registrar funções internas existentes no registry.  
\- Manter ações Bison atuais, mas permitir que algumas deleguem ao registry.  
  
Fase 3 — Adicionar chamada genérica  
\- Estender lexer para IDENT genérico, se ainda não houver token adequado.  
\- Estender Bison para genericFunctionCall: IDENT "(" argumentList? ")".  
\- Inicialmente avaliar por registry, sem remover funções antigas.  
  
Fase 4 — Plugin API  
\- Criar API de registro: registerFunction(descriptor, callback).  
\- PluginManager registra funções após carregar plugin.  
\- Descarregamento invalida funções do plugin.  
  
Fase 5 — Migração controlada  
\- Migrar fNQ, fMR, fNR, fNUMSET etc. para registry.  
\- Manter aliases legados para não quebrar modelos existentes.  
\- Emitir warnings apenas quando houver função obsoleta documentada.  
  
Fase 6 — AST explícita  
\- Separar parsing de avaliação.  
\- Eliminar avaliação direta em ações Bison gradualmente.  
\- Corrigir reentrância de Formula e null\-safety do contexto.

Arquivos prováveis a afetar, a validar localmente antes de qualquer patch:

source/parser/parserBisonFlex/bisonparser.yy  
source/parser/parserBisonFlex/lexerparser.ll  
source/parser/Genesys++-driver.h  
source/parser/Genesys++-driver.cpp  
source/parser/obj\_t.h  
source/parser/obj\_t.cpp  
source/parser/CMakeLists.txt  
source/kernel/simulator/...        \# provável local do RuntimeContext ou integração com Model/Simulation
source/plugins/...                 \# API futura de registro por plugin
source/tests/unit/...              \# testes de parser/evaluator

- - -

## 7\. Validação

A validação deve ser incremental e orientada a regressão. O README atual recomenda CMake presets, build com Ninja e testes via

ctest

; também já documenta presets para testes, AddressSanitizer e UndefinedBehaviorSanitizer.

Critérios mínimos de aceitação:

1.  Expressões aritméticas existentes continuam funcionando.
2.  Operadores lógicos/relacionais preservam precedência e associatividade.
3.  Funções matemáticas internas funcionam pelo caminho legado e pelo registry.
4.  Funções probabilísticas preservam tratamento de erro.
5.  Queue
    
    ,
    
    Resource
    
    ,
    
    Set
    
    ,
    
    Variable
    
    e
    
    Formula
    
    não quebram modelos existentes.
6.  Plugin fake registra função nova, por exemplo
    
    FakeAdd(a,b)
    
    .
7.  Expressão
    
    FakeAdd(2,3)
    
    é parseada, resolvida e avaliada como
    
    5
    
    .
8.  Função ausente gera erro claro: nome, aridade esperada, plugins carregados.
9.  Plugin ausente em modelo salvo gera diagnóstico claro, não crash.
10.  Conflito de nome é detectado.
11.  Aridade incompatível é detectada.
12.  Tipo incompatível é detectado.
13.  Callback de plugin que lança exceção não derruba o simulador silenciosamente.
14.  Testes cobrem parsing, binding semântico e avaliação.

Comandos de validação esperados, após patch real:

cmake \--preset debug  
cmake \--build \--preset debug  
ctest \--preset debug  
  
cmake \--preset tests\-kernel\-unit  
cmake \--build \--preset tests\-kernel\-unit\-run  
ctest \--preset tests\-kernel\-unit  
  
cmake \--preset asan  
cmake \--build \--preset asan  
ctest \--preset asan  
  
cmake \--preset ubsan  
cmake \--build \--preset ubsan  
ctest \--preset ubsan

- - -

## 8\. Riscos remanescentes

| Risco | Mitigação |
| --- | --- |
| Conflito de nomes entre plugins | Namespaces obrigatórios:<br><br>PluginName.FunctionName<br><br>; aliases globais opcionais e validados. |
| Quebra de modelos existentes | Manter aliases legados; adicionar testes golden para expressões antigas. |
| Aridade incompatível | FunctionDescriptor<br><br>com aridade mínima/máxima e validação antes de execução. |
| Tipos incompatíveis | Introduzir<br><br>ExpressionValue<br><br>tipado, mesmo que inicialmente só suporte<br><br>double<br><br>,<br><br>string<br><br>,<br><br>bool<br><br>, referência MDD. |
| Plugin ausente | Salvar dependências de função no modelo: plugin id, função, versão. |
| Função removida em plugin novo | Versionamento semântico de função; diagnóstico de incompatibilidade. |
| Callback inseguro | Capturar exceções; retornar erro semântico; impedir propagação bruta para o loop de simulação. |
| ABI instável entre plugins | Preferir interface C++ abstrata estável ou ponte C (<br><br>extern "C"<br><br>) para registro inicial; evitar expor STL em ABI pública se plugins forem binários independentes. |
| Performance | Resolver/bindar função uma vez por AST, não a cada avaliação; cache invalidável quando registry muda. |
| Ambiguidade gramatical | Não introduzir operadores dinâmicos na fase inicial. |
| Dificuldade de debug | Funções registradas devem expor documentação, plugin de origem, assinatura e local de registro. |
| Reentrância de<br><br>Formula | Separar AST/evaluator e contexto de avaliação; evitar reinvocar parser global de modo não reentrante. |

- - -

## 9\. Próximos passos

Recomendação objetiva: **evoluir o parser atual Bison/Flex com extensão semântica via**

**FunctionRegistry**

**e AST/resolução tardia**, não substituir o parser nem implementar gramática dinâmica neste momento.

Plano técnico imediato:

1.  Inventariar todas as funções reconhecidas em
    
    bisonparser.yy
    
    e
    
    lexerparser.ll
    
    .
2.  Criar testes de regressão para expressões atuais antes de alterar o parser.
3.  Definir
    
    FunctionDescriptor
    
    ,
    
    FunctionRegistry
    
    ,
    
    ExpressionValue
    
    e
    
    RuntimeContext
    
    .
4.  Registrar funções internas atuais no registry.
5.  Adicionar produção genérica de chamada de função, preservando tokens legados.
6.  Criar plugin fake apenas para teste de registro dinâmico.
7.  Migrar funções de
    
    Queue
    
    ,
    
    Resource
    
    ,
    
    Set
    
    ,
    
    Variable
    
    e
    
    Formula
    
    gradualmente.
8.  Manter compatibilidade textual com modelos existentes.
9.  Só depois avaliar operadores dinâmicos ou Pratt parser para um submódulo específico de expressões.
10.  Não adotar gramática externa carregável, PEG adaptável ou GLR/Earley enquanto o problema principal for apenas “novas funções de plugin”.

Conclusão: para o GenESyS, a linha tecnicamente mais robusta é **gramática base estável + chamadas genéricas + registry semântico + callbacks de plugin + testes de regressão**. Isso resolve a maioria dos casos de extensibilidade de plugins com menor risco que gramática runtime mutável.
