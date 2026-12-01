# Diagramas de Fluxo de Dados (DFD) — Analisador Java em C

**Projeto:** `compilador-java-c` · **Escopo:** subconjunto didático de Java · **Notação:** representação de processos, entidades externas, armazenamentos e fluxos de dados em Mermaid.

Este documento complementa o relatório técnico e serve à apresentação. **O DFD descreve a circulação de dados; não é um componente C que o compilador precise executar.** O código efetivamente executável está em `main.c`, `lexer.c`, `parser.c`, `ast.c`, `semantic.c` e `symbol_table.c`.

## DFD de contexto (nível 0)

O usuário passa o caminho do arquivo Java pela linha de comando. O programa recebe seu conteúdo e devolve resultados no terminal.

```mermaid
flowchart LR
    U["Entidade externa: usuário / terminal"]
    P(("0. Analisador Java em C"))
    U -->|"Caminho e conteúdo do arquivo-fonte Java"| P
    P -->|"Tokens, tabela de símbolos, AST quando disponível e resultado"| U
    P -->|"Diagnósticos com linha, coluna e descrição"| U
```

## DFD detalhado (nível 1)

Neste nível, o processo 0 é decomposto nas três análises. Os armazenamentos abaixo são **estruturas em memória**, não bancos de dados nem arquivos criados pelo programa.

```mermaid
flowchart TB
    U["Entidade externa: usuário / terminal"]
    P0(("0. Leitura e coordenação — main.c"))
    P1(("1. Análise léxica — lexer.c"))
    P2(("2. Análise sintática — parser.c"))
    P3(("3. Construção da AST — parser.c / ast.c"))
    P4(("4. Análise semântica — semantic.c"))
    S1[("D1. Vetor de tokens")]
    S2[("D2. Tabela de símbolos léxica — hash")]
    S3[("D3. AST — nós em memória")]
    S4[("D4. Declarações / tipos / escopos em memória")]
    R(("5. Apresentação de resultados — main.c"))

    U -->|"Caminho do arquivo Java"| P0
    P0 -->|"Caracteres do arquivo"| P1
    P1 -->|"Sequência de tokens"| S1
    P1 -->|"Identificadores e posições"| S2
    S1 -->|"Tokens a validar"| P2
    P2 -->|"Tokens com sintaxe aceita"| P3
    P3 -->|"Nós e relações da árvore"| S3
    S3 -->|"Estrutura a verificar"| P4
    P4 <-->|"Consulta e atualização de símbolos e escopos"| S4
    S1 -->|"Tokens classificados e resumo léxico"| R
    S2 -->|"Identificadores e ocorrências"| R
    S3 -->|"Árvore indentada"| R
    S4 -->|"Tabela de símbolos semântica (tipos, escopos e parâmetros)"| R
    P1 -->|"Erros léxicos"| R
    P2 -->|"Erros sintáticos"| R
    P3 -->|"Erro ao construir AST, se houver"| R
    P4 -->|"Erros semânticos"| R
    R -->|"Tabelas, diagnósticos e resultado"| U
```

### Como interpretar

| Elemento | Implementação no código | Dados principais |
| --- | --- | --- |
| Leitura e coordenação | `main.c` | Arquivo-fonte e execução das etapas |
| Análise léxica | `lexer.c` | Tokens, linha, coluna, contadores de comentários e erros |
| D1: vetor de tokens | `lexer.h` / `lexer.c` | Lista de tokens para o parser |
| D2: tabela de símbolos léxica | `symbol_table.c` | Identificador, primeira ocorrência e quantidade (hash com 211 baldes) |
| Análise sintática / criação da AST | `parser.c` e `ast.c` | Validação gramatical e árvore (*first-child / next-sibling*) |
| D3: AST | `ast.h` / `ast.c` | Nós com categoria, filhos, irmãos, tipo e posição |
| Análise semântica / D4 | `semantic.c` | Pilha de escopos + registro completo de declarações (tipos, escopos e assinaturas) |
| Apresentação de resultados | `main.c` | Tokens, resumo léxico, tabela léxica, AST, tabela semântica e erros por etapa |

**Importante sobre o fluxo real:** a tabela de símbolos léxica e o resumo léxico são impressos mesmo se houver erros na entrada. Erros **léxicos** impedem a etapa sintática (`return 2`); erros **sintáticos** impedem a construção/checagem semântica (`return 3`). Quando a AST é construída sem erros, o compilador imprime a árvore indentada e a **tabela de símbolos semântica** (`=== TABELA DE SIMBOLOS SEMANTICA ===`), exibindo nome, categoria (`campo`, `metodo`, `parametro`, `variavel`), tipo, nível de escopo, posição e parâmetros antes de listar os erros semânticos (`return 4` ou `0`).

## AFD não é DFD

- **AFD — Autômato Finito Determinístico:** modelo de reconhecimento de tokens; seus diagramas estão em `documentacao/Referencia_10_Automatos_Java.docx`.
- **DFD — Diagrama de Fluxo de Dados:** mostra processos, dados e armazenamentos; são os dois diagramas deste arquivo.
- **AST — Árvore Sintática Abstrata:** representa a estrutura do programa analisado, construída e impressa pelo compilador.

## Demonstração

```bash
make
./compilador testes/Valido.java
./compilador testes/ErroLexico.java
./compilador testes/ErroSintatico.java
./compilador testes/ErroSemantico.java
```

No Windows com MinGW: `mingw32-make` e `.\compilador.exe testes\Valido.java` (analogamente para os outros testes).

Para apresentar: mostre primeiro o DFD de contexto, depois o DFD detalhado; abra `main.c` para demonstrar o encadeamento das análises e `symbol_table.c`, `parser.c`, `ast.c` e `semantic.c` para explicar os armazenamentos e operações.
