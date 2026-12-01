# Analisador Java (subconjunto) implementado em C

Disciplina: Compiladores — Professora Amanda Danielle Lima de Oliveira

Repositório: https://github.com/daviaguiarms/compilador-java-c

Grupo de Java (apresentação 26/11/2026):
- Bruno Trindade Friaça Moreira
- Davi Aguiar Macedo Santos
- Gustavo Costa Nascimento
- Lucas Henrique de Souza e Sá

## Objetivo

Implementar manualmente, em C11, as análises léxica, sintática e semântica para um **subconjunto didático da linguagem Java**. Não gera bytecode e não substitui `javac`.

## Compilar e executar

É necessário GCC/Clang e `make`. Python 3 é usado apenas nos testes automatizados. No terminal, a partir desta pasta:

```bash
make
./compilador testes/Valido.java
./compilador testes/ErroLexico.java
./compilador testes/ErroSintatico.java
./compilador testes/ErroSemantico.java
make test
```

No Windows com MinGW, use `mingw32-make` no lugar de `make`. Se o Python estiver instalado com outro nome, informe-o, por exemplo: `mingw32-make test PYTHON=py`.

Também é possível compilar e executar sem `make` e sem Python, no PowerShell:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic main.c lexer.c parser.c semantic.c ast.c symbol_table.c -o compilador.exe
.\compilador.exe testes\Valido.java
```

Retorno: `0` válido; `1` erro de uso/arquivo; `2` erro léxico; `3` erro sintático; `4` erro semântico.

### Eclipse CDT no Windows

Atualize o projeto com **F5**, compile em **Project > Build Project** e abra
**Run > Run Configurations... > C/C++ Application > Compilador_Valido**.
O arquivo `Compilador_Valido.launch` já informa `compilador.exe`, o argumento
`testes/Valido.java` e a pasta de trabalho do projeto. Não use a configuração
automática Core Build chamada apenas `compilador`, que pode gerar
`buildConfig is null` neste projeto Makefile. Mais detalhes e ajustes do
indexador em `documentacao/ECLIPSE.md`.

## Organização

- `main.c`: leitura do arquivo, nomes dos participantes, execução das etapas e impressão dos resultados.
- `lexer.c/.h`: scanner manual sem Lex/Flex, posição dos tokens e erros léxicos.
- `symbol_table.c/.h`: tabela inicial de identificadores lexicais.
- `parser.c/.h`: parser descendente recursivo para validar a sintaxe e construir a AST do subconjunto.
- `ast.c/.h`: nós da árvore, ligação entre filhos, impressão indentada e liberação de memória.
- `semantic.c/.h`: percurso da AST, tabela de declarações, escopos e validações de tipos e chamadas.
- `testes/`: entradas válidas e inválidas e script de regressão.
- `Makefile`: build e testes.

## Recursos reconhecidos na fase semântica

Classes simples, campos, métodos estáticos ou de instância, parâmetros, tipos primitivos, `String`, variáveis locais, vetores unidimensionais básicos, chamadas de métodos da classe corrente, `System.out.print/println`, expressões aritméticas/relacionais/lógicas, atribuições compostas (`+=`, `-=`, `*=`, `/=`, `%=`, incluindo concatenação `String += expr`), `if/else`, `while`, `do-while`, `for`, `break`/`continue`, `return` e blocos.

As verificações incluem uso de variável não declarada, redeclaração no mesmo escopo, incompatibilidade de tipos e promoções numéricas (incluindo `byte -> short`), retorno obrigatório em métodos não-`void`, `break`/`continue` apenas dentro de laços, proibição de atribuir em `this` ou `.length`, condições booleanas, escopos aninhados e aridade/tipo de argumentos de métodos da classe corrente. As chamadas podem usar nome simples, `this.metodo(...)` ou `NomeDaClasse.metodo(...)`. Campos de classes diferentes não compartilham escopo. O programa imprime tanto a **tabela de símbolos léxica** (ocorrências na tabela hash) quanto a **tabela de símbolos semântica** (nome, categoria, tipo, escopo, posição e parâmetros) e um resumo léxico (tokens, identificadores e comentários).

O fluxo é: arquivo → tokens, tabela léxica e resumo → validação sintática → AST → tabela semântica e verificação semântica. Uma etapa com erros impede a próxima. A construção da AST usa as mesmas rotinas básicas de leitura de tokens do parser. Construções reconhecidas pela sintaxe, mas fora do subconjunto da AST, continuam sendo informadas na etapa semântica, com retorno `4`.

## Limitações declaradas

O projeto não implementa toda a linguagem Java: não faz compilação real, resolução de imports/classes externas, overload, generics complexos, herança, inferência de tipos de declarações, lambda, method reference, `switch` moderno, exceções, arrays multidimensionais ou inicializados com `{...}` no núcleo semântico. Também não implementa a resolução completa de tipos nominais e construtores, visibilidade, distinção de `static`/instância, inicialização definitiva de variáveis, análise completa de fluxo (CFG) e Unicode completo (aceita ASCII e letras latinas acentuadas UTF-8 em identificadores, rejeitando símbolos e emojis inválidos). Há construções aceitas pelo parser sintático que não estão cobertas pela AST/semântica; nesses casos o programa poderá informar erro de subconjunto. Conversões numéricas e atribuições compostas são aproximadas. A regra didática de escopos permite alguns sombreamentos locais que Java rejeita. O suporte à API externa é restrito a `System.out.print/println`; outras chamadas de membros externos são rejeitadas como fora do subconjunto.

Para evitar estouro de pilha, o parser limita a 128 regras recursivas simultâneas; a AST também tem limite de 128 níveis. Isso não equivale a aceitar 128 pares de parênteses, pois cada construção envolve várias regras. Entradas que excedem os limites recebem diagnóstico, e a árvore é liberada sem recursão.

Para a apresentação use **os arquivos de teste incluídos**, que demonstram o subconjunto efetivamente implementado. Testes desconhecidos da professora podem usar recursos fora do escopo; nesse caso explique a limitação, sem afirmar conformidade integral com Java.

## Testes e refatoração

`make test` (ou `python testes/rodar_testes.py`) executa os seis casos de demonstração, os 81 arquivos em `testes/revisao/` e nove casos temporários de robustez/entrada, totalizando **96 casos**. O script verifica códigos de retorno e mensagens. Os casos temporários cobrem limites de aninhamento, AST profunda, UTF-8 com BOM/CRLF e posição de comentário não fechado. Para executar apenas os arquivos de revisão: `python testes/testar_revisao.py` (ou `python3` em sistemas que usam esse nome).

A refatoração foi orientada por `documentacao/Enunciado_Oficial.pdf`. Manteve os módulos na raiz, sem bibliotecas externas nem novas funcionalidades de Java. Corrigiu as chamadas de diagnóstico que impediam a compilação e separou a construção da AST da análise semântica.

A revisão crítica e as correções posteriores trataram tipos de elementos/tamanhos de vetores, escopos de classes, promoção numérica (incluindo `byte -> short`), valores `void`, membros, limites de recursão, impressão da tabela de símbolos semântica, suporte a `do-while` na AST, validação de `break`/`continue` fora de laço, retorno obrigatório em métodos não-`void`, operador `%=`, `String += expr`, posição de erros de `N_CALL`/`N_INDEX`, atribuição indevida em `this` e rejeição léxica de símbolos não-ASCII/emojis em identificadores. Os **96/96 casos** foram compilados com GCC/MinGW C11 (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wstrict-prototypes -O2`) sem avisos e executados diretamente por `python testes/rodar_testes.py`.

**Aprovação nos testes não equivale à implementação completa de Java.** Permanecem as limitações do subconjunto descritas acima.

## Materiais de entrega

- Relatório técnico atual: [`documentacao/Relatorio_Tecnico_Atualizado.pdf`](documentacao/Relatorio_Tecnico_Atualizado.pdf) — 8 páginas, com gramática EBNF, arquitetura, testes, limitações e uso de IA.
- Fonte editável do relatório: [`documentacao/Relatorio_Tecnico_Atualizado.html`](documentacao/Relatorio_Tecnico_Atualizado.html).
- **DFD do compilador**: [`documentacao/DFD.md`](documentacao/DFD.md) — diagramas de contexto e nível 1, com explicação dos processos e dos armazenamentos.
- Roteiro de apresentação: [`documentacao/APRESENTACAO.md`](documentacao/APRESENTACAO.md). O PowerPoint antigo foi retirado do repositório.
