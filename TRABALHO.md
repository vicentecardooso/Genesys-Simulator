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