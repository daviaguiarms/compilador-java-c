# Analisador Java em C — roteiro de apresentação

Material equivalente a slides. Duração: 10 minutos, mais 5 de arguição.
O grupo deve dividir a fala entre **todos os integrantes** e ensaiar os comandos.

## 1. Repositório GitHub, commits e objetivo — 1 minuto

- Abrir o repositório no GitHub (`https://github.com/daviaguiarms/compilador-java-c`) e mostrar o histórico de commits dos integrantes.
- Reconhecer um subconjunto de Java, com implementação manual em C11.
- Executar análise léxica, sintática e semântica; não gerar bytecode.
- Referência: `Enunciado_Oficial.pdf` e relatório atualizado nesta pasta.

> **Fluxo de dados:** abrir também [DFD.md](DFD.md), que contém o DFD de contexto e o DFD nível 1 exibidos pelo GitHub. Esses diagramas são documentação, não gráficos produzidos automaticamente pelo programa.

## 2. Como os módulos se conectam — 1 minuto (mostrar DFD, tabelas e AST)

```text
main → lexer → tokens, tabela hash léxica e resumo → parser → AST → semantic (tabela semântica)
```

- `ast` representa (first-child / next-sibling), imprime e libera iterativamente os nós.
- Tabela léxica (hash de 211 baldes com encadeamento por índices) conta identificadores; tabela semântica (pilha de escopos + registro impresso) associa declarações a categorias, tipos, escopos e parâmetros.
- A escolha de descida recursiva + Pratt parsing facilita relacionar funções à gramática e precedência.

## 3. Programa válido ao vivo — 3 minutos

```powershell
mingw32-make
.\compilador.exe testes\Valido.java
```

No Linux, usar `make` e `./compilador testes/Valido.java`.

- Mostrar tokens, **tabela de símbolos léxica**, resumo léxico, **AST indentada**, **tabela de símbolos semântica** e **tabela/seção de erros** (`Nenhum.`).
- Explicar a chamada `dobrar`, a condição booleana e o escopo de `i` no `for` (escopo 4).
- Abrir `parser.c` e `semantic.c` para relacionar um nó às suas verificações.

## 4. Erro léxico e sintático ao vivo — 2 minutos

```powershell
.\compilador.exe testes\ErroLexico.java
.\compilador.exe testes\ErroSintatico.java
```

- Mostrar **tabela de símbolos léxica** e **erros** com linha, coluna e descrição.
- Explicar por que não continuar às próximas etapas quando a entrada está inválida (barreira de fases).

## 5. Erro semântico ao vivo — 2 minutos

```powershell
.\compilador.exe testes\ErroSemantico.java
```

- Mostrar **tabela de símbolos léxica**, **AST**, **tabela de símbolos semântica** e os **6 erros semânticos** (redeclaração, uso antes da declaração, tipo incompatível, aridade de função, condição não-booleana e saída de escopo).
- Mostrar que o programa tem sintaxe correta e semântica incorreta.

## 6. Validação e limitações — 1 minuto

- **96 casos aprovados (`96/96`)** executados com `python testes/rodar_testes.py`: 6 demonstrações, 81 arquivos em `testes/revisao/` e 9 casos gerados de robustez/entrada.
- Compilação limpa em GCC/MinGW C11 com `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wstrict-prototypes -O2`.
- Não prometer Java completo: há limitações de classes externas, sobrecarga, herança, análise completa de fluxo e recursos avançados. Declarar o apoio de IA e a responsabilidade dos integrantes, conforme o relatório.

## Perguntas para ensaiar

1. Qual a diferença entre token, nó da AST e símbolo semântico?
2. Como a precedência altera a árvore de uma expressão?
3. Por que sair de um escopo remove declarações?
4. Onde são verificadas aridade e compatibilidade de argumentos?
5. Por que passar nos testes não demonstra conformidade completa com Java?
