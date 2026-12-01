# Árvore Sintática Abstrata (AST) do Compilador Java Didático

## Documento Técnico \- Explicação Completa

---

## 1\. Introdução

### 1.1 O que é a AST?

A **AST (Abstract Syntax Tree)** é uma representação em forma de árvore da estrutura lógica do código-fonte. Ela é "abstrata" porque:

- **Remove elementos sintáticos irrelevantes**: parênteses, ponto-e-vírgula, chaves, palavras-chave de sintaxe  
- **Mantém apenas a essência**: a estrutura e os relacionamentos entre as construções do programa

### 1.2 Papel da AST no Compilador

```
┌──────────────┐     ┌──────────────┐     ┌──────────────┐     ┌──────────────┐
│   CÓDIGO     │     │    LEXER     │     │   PARSER     │     │  SEMÂNTICO   │
│   FONTE      │────▶│              │────▶│              │────▶│              │
│   (texto)    │     │  (tokens)    │     │   (AST)      │     │ (validação)  │
└──────────────┘     └──────────────┘     └──────────────┘     └──────────────┘
                                                │
                                                ▼
                                          A AST é a
                                          PONTE entre
                                          sintaxe e
                                          semântica
```

A AST serve como estrutura intermediária que:

1. **Captura a hierarquia** do programa (classes contêm métodos, métodos contêm instruções, etc.)  
2. **Facilita a análise semântica** (percorrer uma árvore é mais fácil que reprocessar tokens)  
3. **Preserva informações de posição** para mensagens de erro precisas

---

## 2\. Estrutura de Dados

### 2.1 Definição do Nó (ast.h)

```c
typedef struct AST {
    NodeKind kind;         // Tipo do nó (N_CLASS, N_IF, N_BINARY, etc.)
    char *text;            // Texto associado (nome, operador, valor literal)
    char *type;            // Tipo declarado ("int", "String", "boolean")
    char *inferred_type;   // Tipo inferido pela análise semântica
    int line;              // Linha no código fonte
    int col;               // Coluna no código fonte
    struct AST *child;     // Ponteiro para o PRIMEIRO filho
    struct AST *next;      // Ponteiro para o PRÓXIMO irmão
} AST;
```

### 2.2 Campos Explicados

| Campo | Tipo | Descrição | Exemplo |
| :---- | :---- | :---- | :---- |
| `kind` | `NodeKind` | Categoria do nó | `N_METHOD`, `N_IF`, `N_BINARY` |
| `text` | `char*` | Texto principal | `"soma"`, `"+"`, `"42"` |
| `type` | `char*` | Tipo declarado | `"int"`, `"String[]"` |
| `inferred_type` | `char*` | Tipo calculado | Usado em `N_INDEX` para tipo do elemento |
| `line` | `int` | Linha no fonte | `15` |
| `col` | `int` | Coluna no fonte | `9` |
| `child` | `AST*` | Primeiro filho | Aponta para o primeiro nó filho |
| `next` | `AST*` | Próximo irmão | Aponta para o próximo nó no mesmo nível |

### 2.3 Técnica Child-Next (Filho-Irmão)

Em vez de usar um array de filhos, usamos ponteiros `child` e `next`:

```
ESTRUTURA TRADICIONAL:              NOSSA ESTRUTURA (child-next):
(array de filhos)                   (lista encadeada)

      ┌─────────┐                        ┌─────────┐
      │   PAI   │                        │   PAI   │
      │filhos[3]│                        │  child──┼───┐
      └─────────┘                        └─────────┘   │
       /   |   \                                       ▼
      ▼    ▼    ▼                            ┌────┐  next  ┌────┐  next  ┌────┐
   [0]   [1]   [2]                           │ F1 │───────▶│ F2 │───────▶│ F3 │
                                             └────┘        └────┘        └────┘
```

**Vantagens:**

- Número variável de filhos sem array dinâmico  
- Memória mais eficiente  
- Estrutura uniforme para todos os nós

---

## 3\. Tipos de Nós (NodeKind)

### 3.1 Enumeração Completa (ast.h)

```c
typedef enum {
    N_PROGRAM,     // Raiz do programa
    N_CLASS,       // Declaração de classe
    N_METHOD,      // Declaração de método
    N_PARAM,       // Parâmetro de método
    N_BLOCK,       // Bloco { ... }
    N_VAR,         // Variável local ou campo
    N_IF,          // Estrutura if-else
    N_WHILE,       // Laço while
    N_FOR,         // Laço for
    N_RETURN,      // Instrução return
    N_EXPR_STMT,   // Expressão como instrução
    N_ASSIGN,      // Atribuição (=, +=, -=, etc.)
    N_BINARY,      // Operação binária (+, -, *, ==, etc.)
    N_UNARY,       // Operação unária (!, -, ++, --)
    N_CALL,        // Chamada de função/método
    N_INDEX,       // Acesso a array [i]
    N_MEMBER,      // Acesso a membro .campo
    N_IDENT,       // Identificador (nome)
    N_LITERAL,     // Literal (número, string, etc.)
    N_NEW,         // Criação com new
    N_EMPTY        // Nó vazio/placeholder
} NodeKind;
```

### 3.2 Categorização dos Nós

```
┌─────────────────────────────────────────────────────────────────┐
│                      TIPOS DE NÓS                               │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  ESTRUTURAIS (organização do programa):                         │
│  ├── N_PROGRAM    → Raiz, contém classes                        │
│  ├── N_CLASS      → Classe, contém métodos e campos             │
│  ├── N_METHOD     → Método, contém parâmetros e corpo           │
│  ├── N_PARAM      → Parâmetro de método                         │
│  └── N_BLOCK      → Bloco de código { ... }                     │
│                                                                 │
│  DECLARAÇÕES:                                                   │
│  └── N_VAR        → Variável local ou campo de classe           │
│                                                                 │
│  CONTROLE DE FLUXO:                                             │
│  ├── N_IF         → Condicional if-else                         │
│  ├── N_WHILE      → Laço while                                  │
│  ├── N_FOR        → Laço for                                    │
│  └── N_RETURN     → Retorno de método                           │
│                                                                 │
│  EXPRESSÕES:                                                    │
│  ├── N_ASSIGN     → Atribuição (=, +=, -=, etc.)                │
│  ├── N_BINARY     → Operação binária (+, -, *, /, ==, etc.)     │
│  ├── N_UNARY      → Operação unária (!, -, ++, --)              │
│  ├── N_CALL       → Chamada de função                           │
│  ├── N_INDEX      → Acesso a array arr[i]                       │
│  ├── N_MEMBER     → Acesso a membro obj.campo                   │
│  ├── N_IDENT      → Identificador (nome de variável)            │
│  ├── N_LITERAL    → Valor literal (42, "texto", true)           │
│  └── N_NEW        → Criação com new                             │
│                                                                 │
│  AUXILIARES:                                                    │
│  ├── N_EXPR_STMT  → Expressão usada como instrução              │
│  └── N_EMPTY      → Nó vazio (placeholder)                      │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

### 3.3 Detalhamento de Cada Tipo de Nó

#### N\_PROGRAM

```
Descrição: Raiz da árvore, representa o programa completo
text:      "Java"
type:      NULL
Filhos:    Lista de N_CLASS

Exemplo:
    Programa [Java]
        ├── Classe [MinhaClasse]
        └── Classe [OutraClasse]
```

#### N\_CLASS

```
Descrição: Declaração de uma classe
text:      Nome da classe
type:      NULL
Filhos:    Lista de N_METHOD e N_VAR (campos)

Exemplo:
    Classe [Calculadora]
        ├── Variavel [PI] : double
        ├── Metodo [soma] : int
        └── Metodo [main] : void
```

#### N\_METHOD

```
Descrição: Declaração de um método
text:      Nome do método
type:      Tipo de retorno
Filhos:    N_PARAM (parâmetros) seguidos de N_BLOCK (corpo)

Exemplo:
    Metodo [soma] : int
        ├── Parametro [a] : int
        ├── Parametro [b] : int
        └── Bloco [{}]
```

#### N\_PARAM

```
Descrição: Parâmetro de método
text:      Nome do parâmetro
type:      Tipo do parâmetro
Filhos:    Nenhum

Exemplo:
    Parametro [args] : String[]
```

#### N\_BLOCK

```
Descrição: Bloco de código delimitado por { }
text:      "{}"
type:      NULL
Filhos:    Lista de instruções

Exemplo:
    Bloco [{}]
        ├── Variavel [x] : int
        ├── Condicional [if]
        └── Retorno [return]
```

#### N\_VAR

```
Descrição: Declaração de variável ou campo
text:      Nome da variável
type:      Tipo declarado
Filhos:    Expressão de inicialização (opcional)

Exemplo:
    Variavel [contador] : int
        └── Literal [0] : int
```

#### N\_IF

```
Descrição: Estrutura condicional if-else
text:      "if"
type:      NULL
Filhos:    1) Condição, 2) Bloco then, 3) Bloco else (opcional)

Exemplo:
    Condicional [if]
        ├── Operacao [>]        ← condição
        │       ├── Ident [x]
        │       └── Literal [0]
        ├── Bloco [{}]          ← then
        └── Bloco [{}]          ← else (opcional)
```

#### N\_WHILE

```
Descrição: Laço while
text:      "while"
type:      NULL
Filhos:    1) Condição, 2) Corpo

Exemplo:
    Enquanto [while]
        ├── Operacao [<]        ← condição
        │       ├── Ident [i]
        │       └── Literal [10]
        └── Bloco [{}]          ← corpo
```

#### N\_FOR

```
Descrição: Laço for tradicional
text:      "for"
type:      NULL
Filhos:    1) Inicialização, 2) Condição, 3) Incremento, 4) Corpo

Exemplo:
    Para [for]
        ├── Variavel [i] : int      ← init
        │       └── Literal [0]
        ├── Operacao [<]            ← condição
        │       ├── Ident [i]
        │       └── Literal [10]
        ├── Unario [++]             ← incremento
        │       └── Ident [i]
        └── Bloco [{}]              ← corpo
```

#### N\_RETURN

```
Descrição: Instrução return
text:      "return"
type:      NULL
Filhos:    Expressão de retorno (opcional)

Exemplo:
    Retorno [return]
        └── Operacao [+]
                ├── Ident [a]
                └── Ident [b]
```

#### N\_ASSIGN

```
Descrição: Atribuição (=, +=, -=, *=, /=, etc.)
text:      O operador de atribuição
type:      NULL
Filhos:    1) Destino (l-value), 2) Valor (r-value)

Exemplo:
    Atribuicao [+=]
        ├── Ident [soma]
        └── Ident [valor]
```

#### N\_BINARY

```
Descrição: Operação binária
text:      O operador (+, -, *, /, ==, !=, <, >, &&, ||, etc.)
type:      NULL
Filhos:    1) Operando esquerdo, 2) Operando direito

Exemplo:
    Operacao [+]
        ├── Ident [a]
        └── Operacao [*]
                ├── Ident [b]
                └── Ident [c]
```

#### N\_UNARY

```
Descrição: Operação unária
text:      O operador (!, -, +, ++, --)
type:      NULL
Filhos:    O operando

Exemplo:
    Unario [!]
        └── Ident [encontrado]
    
    Unario [++]
        └── Ident [i]
```

#### N\_CALL

```
Descrição: Chamada de função/método
text:      "chamada"
type:      NULL
Filhos:    1) Função/método, 2+) Argumentos

Exemplo:
    Chamada [chamada]
        ├── Ident [soma]           ← função
        ├── Literal [10] : int     ← arg 1
        └── Literal [20] : int     ← arg 2
```

#### N\_INDEX

```
Descrição: Acesso a elemento de array
text:      "[]"
type:      NULL (inferred_type terá o tipo do elemento)
Filhos:    1) Array, 2) Índice

Exemplo:
    Indice [[]
        ├── Ident [numeros]
        └── Ident [i]
```

#### N\_MEMBER

```
Descrição: Acesso a membro de objeto
text:      Nome do membro
type:      NULL
Filhos:    O objeto

Exemplo (para obj.campo):
    Membro [campo]
        └── Ident [obj]

Exemplo (para System.out.println):
    Membro [println]
        └── Membro [out]
                └── Ident [System]
```

#### N\_IDENT

```
Descrição: Identificador (referência a variável, parâmetro, etc.)
text:      Nome do identificador
type:      NULL (será resolvido pelo semântico)
Filhos:    Nenhum

Exemplo:
    Identificador [contador]
```

#### N\_LITERAL

```
Descrição: Valor literal
text:      O valor como string
type:      Tipo do literal
Filhos:    Nenhum

Exemplos:
    Literal [42] : int
    Literal [3.14] : double
    Literal ["Hello"] : String
    Literal [true] : boolean
    Literal [null] : null
```

#### N\_NEW

```
Descrição: Criação de objeto ou array
text:      "new"
type:      Tipo sendo criado
Filhos:    Argumentos do construtor OU tamanho do array

Exemplos:
    Novo [new] : int[]
        └── Literal [10] : int    ← tamanho do array
    
    Novo [new] : Scanner
        └── Membro [in]           ← argumento do construtor
                └── Ident [System]
```

#### N\_EMPTY

```
Descrição: Nó vazio (placeholder)
text:      Varia ("init", "cond", ";", "erro")
type:      NULL
Filhos:    Nenhum

Uso: Representa partes opcionais ausentes (ex: for sem inicialização)
```

#### N\_EXPR\_STMT

```
Descrição: Expressão usada como instrução (statement)
text:      "expressao"
type:      NULL
Filhos:    A expressão

Exemplo (para i++;):
    Instrucao [expressao]
        └── Unario [++]
                └── Ident [i]
```

---

## 4\. Funções de Manipulação (ast.c)

### 4.1 Criação de Nó

```c
AST *ast_new(NodeKind kind, const char *text, const char *type, 
             int line, int col) {
    // Aloca memória zerada (child e next serão NULL)
    AST *node = (AST *)calloc(1, sizeof(AST));
    
    if (node == NULL) {
        fprintf(stderr, "Erro fatal: memoria insuficiente.\n");
        exit(EXIT_FAILURE);
    }
    
    node->kind = kind;
    node->text = duplicar_texto(text);  // Copia a string
    node->type = duplicar_texto(type);  // Copia a string
    node->line = line;
    node->col = col;
    // child = NULL, next = NULL (por causa do calloc)
    
    return node;
}
```

### 4.2 Adição de Filho

```c
void ast_add(AST *parent, AST *child) {
    // Validação
    if (parent == NULL || child == NULL) {
        return;
    }
    
    // Se não tem filhos, este será o primeiro
    if (parent->child == NULL) {
        parent->child = child;
        return;
    }
    
    // Senão, encontra o último filho e adiciona como irmão
    AST *last = parent->child;
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = child;
}
```

**Visualização:**

```
ANTES de ast_add(pai, novo):        DEPOIS de ast_add(pai, novo):

    PAI                                  PAI
     │                                    │
     └──▶ F1 ──▶ F2 ──▶ NULL             └──▶ F1 ──▶ F2 ──▶ NOVO ──▶ NULL
```

### 4.3 Impressão da Árvore

```c
void ast_print(const AST *node, int level) {
    // Limite de segurança para evitar stack overflow
    if (node != NULL && level >= 128) {
        puts("... (limite de exibicao da AST)");
        return;
    }
    
    // Percorre a lista de irmãos no mesmo nível
    for (; node != NULL; node = node->next) {
        // Imprime indentação (2 espaços por nível)
        for (int i = 0; i < level; i++) {
            printf("  ");
        }
        
        // Imprime o tipo do nó em português
        printf("%s", ast_kind(node->kind));
        
        // Imprime o texto entre colchetes, se existir
        if (node->text != NULL) {
            printf(" [%s]", node->text);
        }
        
        // Imprime o tipo após dois-pontos, se existir
        if (node->type != NULL) {
            printf(" : %s", node->type);
        }
        
        // Imprime a linha
        printf(" (linha %d)\n", node->line);
        
        // Recursivamente imprime os filhos
        ast_print(node->child, level + 1);
    }
}
```

### 4.4 Liberação de Memória (Sem Recursão)

```c
void ast_free(AST *node) {
    while (node != NULL) {
        AST *next = node->next;
        
        // TÉCNICA: "Achatar" a árvore
        // Transforma filhos em irmãos para evitar recursão profunda
        if (node->child != NULL) {
            // Encontra o último filho
            AST *last = node->child;
            while (last->next != NULL) {
                last = last->next;
            }
            // Conecta os irmãos originais após os filhos
            last->next = next;
            // O próximo a processar é o primeiro filho
            next = node->child;
        }
        
        // Libera as strings do nó
        free(node->text);
        free(node->type);
        free(node->inferred_type);
        
        // Libera o nó
        free(node);
        
        // Avança para o próximo
        node = next;
    }
}
```

**Por que não usar recursão?**

Se a AST tiver 1000 níveis de profundidade, uma função recursiva faria 1000 chamadas empilhadas, possivelmente causando stack overflow. A técnica de "achatamento" transforma a árvore em uma lista linear que é processada iterativamente.

**Visualização do processo:**

```
ÁRVORE ORIGINAL:
        A
       /|\
      B C D
     /|
    E F

PROCESSO DE ACHATAMENTO:

Passo 1: Processa A
         Filhos de A (B,C,D) viram lista antes de next(A)
         Lista: B → C → D

Passo 2: Processa B
         Filhos de B (E,F) viram lista antes de C
         Lista: E → F → C → D

Passo 3: Processa E (sem filhos)
         Lista: F → C → D

Passo 4: Processa F (sem filhos)
         Lista: C → D

Passo 5: Processa C (sem filhos)
         Lista: D

Passo 6: Processa D (sem filhos)
         Lista: vazia

TODOS OS NÓS LIBERADOS SEM RECURSÃO!
```

### 4.5 Nome do Tipo de Nó

```c
const char *ast_kind(NodeKind kind) {
    static const char *names[] = {
        "Programa",       // N_PROGRAM
        "Classe",         // N_CLASS
        "Metodo",         // N_METHOD
        "Parametro",      // N_PARAM
        "Bloco",          // N_BLOCK
        "Variavel",       // N_VAR
        "Condicional",    // N_IF
        "Enquanto",       // N_WHILE
        "Para",           // N_FOR
        "Retorno",        // N_RETURN
        "Instrucao",      // N_EXPR_STMT
        "Atribuicao",     // N_ASSIGN
        "Operacao",       // N_BINARY
        "Unario",         // N_UNARY
        "Chamada",        // N_CALL
        "Indice",         // N_INDEX
        "Membro",         // N_MEMBER
        "Identificador",  // N_IDENT
        "Literal",        // N_LITERAL
        "Novo",           // N_NEW
        "Vazio"           // N_EMPTY
    };
    
    if (kind < 0 || kind > N_EMPTY) {
        return "Desconhecido";
    }
    return names[kind];
}
```

---

## 5\. Construção da AST (parser.c)

### 5.1 Visão Geral

A AST é construída pela função `construir_ast()` no arquivo `parser.c`. O processo percorre os tokens e cria nós recursivamente.

```c
AST *construir_ast(const VetorTokens *tokens, ListaErrosSintaticos *erros);
```

### 5.2 Funções Auxiliares

```c
// Cria um nó usando a posição do token atual
static AST *novo_no_atual(Parser *parser, NodeKind categoria, 
                          const char *texto, const char *tipo) {
    const Token *token = token_atual(parser);
    return ast_new(categoria, texto, tipo, token->linha, token->coluna);
}

// Lê um tipo (int, String, int[], etc.)
static char *ler_tipo_ast(Parser *parser) {
    char tipo[256];
    snprintf(tipo, sizeof(tipo), "%s", lexema_atual(parser));
    avancar(parser);
    
    // Verifica se é array (int[], String[], etc.)
    while (lexema_e(parser, "[") && strcmp(lexema_relativo(parser, 1), "]") == 0) {
        avancar(parser);  // [
        avancar(parser);  // ]
        strcat(tipo, "[]");
    }
    
    return copiar_texto_ast(tipo);
}

// Determina o tipo de um literal
static const char *tipo_literal_ast(const Token *token) {
    switch (token->tipo) {
        case TOK_LITERAL_INTEIRO:   return "int";   // ou "long" se tiver L
        case TOK_LITERAL_DECIMAL:   return "double"; // ou "float" se tiver f
        case TOK_LITERAL_TEXTO:     return "String";
        case TOK_LITERAL_CARACTERE: return "char";
        case TOK_LITERAL_BOOLEANO:  return "boolean";
        default:                    return "null";
    }
}
```

### 5.3 Construção de Expressões Primárias

```c
static AST *construir_primaria(Parser *parser) {
    if (!entrar_regra(parser)) {
        return novo_no_atual(parser, N_EMPTY, "erro", NULL);
    }
    
    const Token *token = token_atual(parser);
    AST *no;
    
    // ========== OPERADORES UNÁRIOS PREFIXOS ==========
    // !, -, +, ++, --
    if (lexema_e(parser, "!") || lexema_e(parser, "-") || 
        lexema_e(parser, "+") || lexema_e(parser, "++") || 
        lexema_e(parser, "--")) {
        
        no = novo_no_atual(parser, N_UNARY, token->lexema, NULL);
        avancar(parser);
        ast_add(no, construir_primaria(parser));  // Operando é filho
    }
    
    // ========== PARÊNTESES ==========
    // ( expressão )
    else if (consumir(parser, "(")) {
        no = construir_expressao(parser, 1);
        exigir(parser, ")");
    }
    
    // ========== NEW ==========
    // new Tipo() ou new Tipo[tamanho]
    else if (consumir(parser, "new")) {
        no = ast_new(N_NEW, "new", NULL, token->linha, token->coluna);
        no->type = ler_tipo_ast(parser);
        
        if (consumir(parser, "(")) {
            // new Classe(args)
            construir_argumentos(parser, no);
        } else if (consumir(parser, "[")) {
            // new Tipo[tamanho]
            if (!lexema_e(parser, "]")) {
                ast_add(no, construir_expressao(parser, 1));
            }
            exigir(parser, "]");
            
            // Adiciona [] ao tipo
            char *tipo = realloc(no->type, strlen(no->type) + 3);
            no->type = tipo;
            strcat(no->type, "[]");
        }
    }
    
    // ========== LITERAIS ==========
    // 42, 3.14, "texto", 'c', true, false, null
    else if (e_literal(parser)) {
        no = novo_no_atual(parser, N_LITERAL, token->lexema, 
                           tipo_literal_ast(token));
        avancar(parser);
    }
    
    // ========== IDENTIFICADORES ==========
    // variavel, this
    else if (identificador_ast(parser) || lexema_e(parser, "this")) {
        no = novo_no_atual(parser, N_IDENT, token->lexema, NULL);
        avancar(parser);
    }
    
    // ========== ERRO ==========
    else {
        registrar_erro_sintatico(parser, "Expressao invalida em '%s'", 
                                 token->lexema);
        no = novo_no_atual(parser, N_EMPTY, "erro", NULL);
        avancar(parser);
    }
    
    // ========== SUFIXOS ==========
    // .membro, (args), [indice], ++, --
    while (!esta_no_fim(parser)) {
        
        // ===== ACESSO A MEMBRO: obj.campo =====
        if (consumir(parser, ".")) {
            AST *membro = novo_no_atual(parser, N_MEMBER, 
                                        lexema_atual(parser), NULL);
            avancar(parser);
            ast_add(membro, no);  // Objeto vira filho do membro
            no = membro;
        }
        
        // ===== CHAMADA DE FUNÇÃO: func(args) =====
        else if (consumir(parser, "(")) {
            AST *chamada = novo_no_atual(parser, N_CALL, "chamada", NULL);
            ast_add(chamada, no);  // Função vira primeiro filho
            construir_argumentos(parser, chamada);
            no = chamada;
        }
        
        // ===== ACESSO A ARRAY: arr[i] =====
        else if (consumir(parser, "[")) {
            AST *indice = novo_no_atual(parser, N_INDEX, "[]", NULL);
            ast_add(indice, no);  // Array vira filho
            ast_add(indice, construir_expressao(parser, 1));  // Índice vira filho
            exigir(parser, "]");
            no = indice;
        }
        
        // ===== PÓS-INCREMENTO/DECREMENTO: i++, i-- =====
        else if (lexema_e(parser, "++") || lexema_e(parser, "--")) {
            AST *unario = novo_no_atual(parser, N_UNARY, 
                                        lexema_atual(parser), NULL);
            avancar(parser);
            ast_add(unario, no);
            no = unario;
        }
        
        else {
            break;
        }
    }
    
    parser->profundidade--;
    return no;
}
```

### 5.4 Construção de Expressões Binárias

```c
static AST *construir_expressao(Parser *parser, int precedencia_minima) {
    if (!entrar_regra(parser)) {
        return novo_no_atual(parser, N_EMPTY, "erro", NULL);
    }
    
    // 1. Lê o lado esquerdo
    AST *esquerda = construir_primaria(parser);
    
    // 2. Enquanto houver operador com precedência suficiente
    while (!esta_no_fim(parser)) {
        int nivel = precedencia_ast(lexema_atual(parser));
        
        // Se precedência menor que o mínimo, para
        if (nivel < precedencia_minima) {
            break;
        }
        
        // 3. Cria o nó da operação
        //    Nível 1 = atribuição (N_ASSIGN)
        //    Outros níveis = operação binária (N_BINARY)
        AST *operacao = novo_no_atual(parser, 
                                      nivel == 1 ? N_ASSIGN : N_BINARY,
                                      lexema_atual(parser), NULL);
        avancar(parser);
        
        // 4. Esquerda vira primeiro filho
        ast_add(operacao, esquerda);
        
        // 5. Lê o lado direito recursivamente
        //    Associatividade à direita (=): mesma precedência
        //    Associatividade à esquerda (+,-,*): precedência + 1
        ast_add(operacao, construir_expressao(parser, 
                          nivel + (nivel == 1 ? 0 : 1)));
        
        // 6. Operação vira o novo lado esquerdo
        esquerda = operacao;
    }
    
    parser->profundidade--;
    return esquerda;
}
```

### 5.5 Construção de Instruções

```c
static AST *construir_instrucao_impl(Parser *parser) {
    
    // ========== BLOCO ==========
    if (lexema_e(parser, "{")) {
        return construir_bloco(parser);
    }
    
    // ========== INSTRUÇÃO VAZIA ==========
    if (consumir(parser, ";")) {
        return novo_no_atual(parser, N_EMPTY, ";", NULL);
    }
    
    // ========== IF / WHILE ==========
    if (lexema_e(parser, "if") || lexema_e(parser, "while")) {
        int condicional = lexema_e(parser, "if");
        AST *no = novo_no_atual(parser, 
                                condicional ? N_IF : N_WHILE,
                                lexema_atual(parser), NULL);
        avancar(parser);
        
        exigir(parser, "(");
        ast_add(no, construir_expressao(parser, 1));  // Condição
        exigir(parser, ")");
        ast_add(no, construir_instrucao(parser));     // Corpo
        
        if (condicional && consumir(parser, "else")) {
            ast_add(no, construir_instrucao(parser)); // Else
        }
        return no;
    }
    
    // ========== FOR ==========
    if (lexema_e(parser, "for")) {
        return construir_for(parser);
    }
    
    // ========== RETURN ==========
    if (lexema_e(parser, "return")) {
        AST *retorno = novo_no_atual(parser, N_RETURN, "return", NULL);
        avancar(parser);
        
        if (!lexema_e(parser, ";")) {
            ast_add(retorno, construir_expressao(parser, 1));
        }
        exigir(parser, ";");
        return retorno;
    }
    
    // ========== DECLARAÇÃO DE VARIÁVEL ==========
    if (tipo_primitivo_ast(parser)) {
        // Verifica se é declaração (tipo seguido de identificador)
        // ...
        return construir_variavel(parser);
    }
    
    // ========== EXPRESSÃO COMO INSTRUÇÃO ==========
    AST *instrucao = novo_no_atual(parser, N_EXPR_STMT, "expressao", NULL);
    ast_add(instrucao, construir_expressao(parser, 1));
    exigir(parser, ";");
    return instrucao;
}
```

### 5.6 Construção de For

```c
static AST *construir_for(Parser *parser) {
    AST *laco = novo_no_atual(parser, N_FOR, "for", NULL);
    avancar(parser);
    exigir(parser, "(");
    
    // FILHO 1: Inicialização
    if (lexema_e(parser, ";")) {
        ast_add(laco, novo_no_atual(parser, N_EMPTY, "init", NULL));
    } else if (tipo_primitivo_ast(parser)) {
        ast_add(laco, construir_variavel(parser));
    } else {
        ast_add(laco, construir_expressao(parser, 1));
    }
    exigir(parser, ";");
    
    // FILHO 2: Condição
    if (lexema_e(parser, ";")) {
        ast_add(laco, novo_no_atual(parser, N_EMPTY, "cond", NULL));
    } else {
        ast_add(laco, construir_expressao(parser, 1));
    }
    exigir(parser, ";");
    
    // FILHO 3: Incremento
    if (lexema_e(parser, ")")) {
        ast_add(laco, novo_no_atual(parser, N_EMPTY, "passo", NULL));
    } else {
        ast_add(laco, construir_expressao(parser, 1));
    }
    exigir(parser, ")");
    
    // FILHO 4: Corpo
    ast_add(laco, construir_instrucao(parser));
    
    return laco;
}
```

### 5.7 Construção de Método

```c
static AST *construir_metodo(Parser *parser, const char *tipo, 
                             const char *nome, int linha, int coluna) {
    AST *metodo = ast_new(N_METHOD, nome, tipo, linha, coluna);
    
    exigir(parser, "(");
    
    // Parâmetros
    if (!lexema_e(parser, ")")) {
        do {
            const Token *token = token_atual(parser);
            char *tipo_param = ler_tipo_ast(parser);
            
            AST *param = ast_new(N_PARAM, 
                                 identificador_ast(parser) ? lexema_atual(parser) : "?",
                                 tipo_param, 
                                 token->linha, token->coluna);
            free(tipo_param);
            
            if (identificador_ast(parser)) {
                avancar(parser);
            }
            
            ast_add(metodo, param);
        } while (consumir(parser, ","));
    }
    
    exigir(parser, ")");
    
    // Corpo
    if (lexema_e(parser, "{")) {
        ast_add(metodo, construir_bloco(parser));
    } else {
        exigir(parser, ";");  // Método abstrato
    }
    
    return metodo;
}
```

### 5.8 Função Principal de Construção

```c
AST *construir_ast(const VetorTokens *tokens, ListaErrosSintaticos *erros) {
    memset(erros, 0, sizeof(*erros));
    
    if (tokens->total == 0) {
        return ast_new(N_PROGRAM, "Java", NULL, 1, 1);
    }
    
    Parser parser = {tokens, 0, 0, erros};
    AST *raiz = novo_no_atual(&parser, N_PROGRAM, "Java", NULL);
    
    while (!esta_no_fim(&parser)) {
        // Pula package e import
        if (consumir(&parser, "package") || consumir(&parser, "import")) {
            while (!esta_no_fim(&parser) && !consumir(&parser, ";")) {
                avancar(&parser);
            }
            continue;
        }
        
        // Pula modificadores
        consumir_modificadores_ast(&parser);
        
        // Espera "class"
        if (!consumir(&parser, "class")) {
            registrar_erro_sintatico(&parser, "Classe esperada");
            avancar(&parser);
            continue;
        }
        
        // Cria o nó da classe
        AST *classe = novo_no_atual(&parser, N_CLASS, 
                                    lexema_atual(&parser), NULL);
        avancar(&parser);
        ast_add(raiz, classe);
        
        if (!exigir(&parser, "{")) break;
        
        // Membros da classe
        while (!esta_no_fim(&parser) && !lexema_e(&parser, "}")) {
            consumir_modificadores_ast(&parser);
            
            if (consumir(&parser, ";")) continue;
            if (lexema_e(&parser, "}")) break;
            
            if (!tipo_primitivo_ast(&parser) && !identificador_ast(&parser)) {
                registrar_erro_sintatico(&parser, "Membro de classe invalido");
                avancar(&parser);
                continue;
            }
            
            construir_membro(&parser, classe);
        }
        
        exigir(&parser, "}");
    }
    
    // Verifica limite de profundidade
    if (!ast_dentro_limite(raiz, 0)) {
        registrar_erro_sintatico(&parser, 
                                 "Limite de profundidade da AST excedido");
    }
    
    return raiz;
}
```

---

## 6\. Uso da AST pela Análise Semântica

### 6.1 Percorrendo a AST

A análise semântica percorre a AST para verificar tipos, escopos e regras:

```c
void semantic_check(AST *root, SemanticErrors *errors) {
    ContextoSemantico contexto = {0};
    contexto.erros = errors;
    
    // Para cada classe na raiz
    for (const AST *classe = root ? root->child : NULL; 
         classe; 
         classe = classe->next) {
        
        contexto.escopo++;
        contexto.nome_classe = classe->text;
        
        // Registra membros da classe
        registrar_membros(&contexto, classe);
        
        // Verifica cada método
        for (const AST *no = classe->child; no; no = no->next) {
            if (no->kind == N_METHOD) {
                verificar_metodo(&contexto, no);
            }
        }
        
        sair_escopo(&contexto);
    }
}
```

### 6.2 Inferência de Tipos

```c
static const char *tipo_expressao(ContextoSemantico *contexto, AST *no) {
    if (no == NULL) return "void";
    
    switch (no->kind) {
        case N_LITERAL:
            return no->type;  // "int", "String", etc.
            
        case N_IDENT: {
            SimboloSemantico *simbolo = buscar_simbolo(contexto, no->text);
            if (simbolo == NULL) {
                erro_semantico(..., "Identificador '%s' nao declarado", no->text);
                return "?";
            }
            return simbolo->tipo;
        }
        
        case N_BINARY:
            return verificar_binaria(contexto, no);
            
        case N_CALL:
            return verificar_chamada(contexto, no);
            
        case N_INDEX: {
            const char *tipo = tipo_expressao(contexto, no->child);
            // Remove [] do tipo: "int[]" → "int"
            // ...
            return tipo_elemento;
        }
        
        // ... outros casos
    }
}
```

---

## 7\. Exemplos Completos

### 7.1 Programa Simples

**Código Java:**

```java
class HelloWorld {
    public static void main(String[] args) {
        System.out.println("Hello!");
    }
}
```

**AST Gerada:**

```
Programa [Java] (linha 1)
  Classe [HelloWorld] (linha 1)
    Metodo [main] : void (linha 2)
      Parametro [args] : String[] (linha 2)
      Bloco [{}] (linha 2)
        Instrucao [expressao] (linha 3)
          Chamada [chamada] (linha 3)
            Membro [println] (linha 3)
              Membro [out] (linha 3)
                Identificador [System] (linha 3)
            Literal ["Hello!"] : String (linha 3)
```

### 7.2 Classe com Cálculos

**Código Java:**

```java
class Calculadora {
    int soma(int a, int b) {
        return a + b;
    }
    
    void main() {
        int resultado = soma(10, 20);
        if (resultado > 25) {
            System.out.println(resultado);
        }
    }
}
```

**AST Gerada:**

```
Programa [Java] (linha 1)
  Classe [Calculadora] (linha 1)
    Metodo [soma] : int (linha 2)
      Parametro [a] : int (linha 2)
      Parametro [b] : int (linha 2)
      Bloco [{}] (linha 2)
        Retorno [return] (linha 3)
          Operacao [+] (linha 3)
            Identificador [a] (linha 3)
            Identificador [b] (linha 3)
    Metodo [main] : void (linha 6)
      Bloco [{}] (linha 6)
        Variavel [resultado] : int (linha 7)
          Chamada [chamada] (linha 7)
            Identificador [soma] (linha 7)
            Literal [10] : int (linha 7)
            Literal [20] : int (linha 7)
        Condicional [if] (linha 8)
          Operacao [>] (linha 8)
            Identificador [resultado] (linha 8)
            Literal [25] : int (linha 8)
          Bloco [{}] (linha 8)
            Instrucao [expressao] (linha 9)
              Chamada [chamada] (linha 9)
                Membro [println] (linha 9)
                  Membro [out] (linha 9)
                    Identificador [System] (linha 9)
                Identificador [resultado] (linha 9)
```

### 7.3 Laço For com Array

**Código Java:**

```java
class Exemplo {
    void processar() {
        int[] numeros = new int[5];
        for (int i = 0; i < numeros.length; i++) {
            numeros[i] = i * 2;
        }
    }
}
```

**AST Gerada:**

```
Programa [Java] (linha 1)
  Classe [Exemplo] (linha 1)
    Metodo [processar] : void (linha 2)
      Bloco [{}] (linha 2)
        Variavel [numeros] : int[] (linha 3)
          Novo [new] : int[] (linha 3)
            Literal [5] : int (linha 3)
        Para [for] (linha 4)
          Variavel [i] : int (linha 4)
            Literal [0] : int (linha 4)
          Operacao [<] (linha 4)
            Identificador [i] (linha 4)
            Membro [length] (linha 4)
              Identificador [numeros] (linha 4)
          Unario [++] (linha 4)
            Identificador [i] (linha 4)
          Bloco [{}] (linha 4)
            Instrucao [expressao] (linha 5)
              Atribuicao [=] (linha 5)
                Indice [[]] (linha 5)
                  Identificador [numeros] (linha 5)
                  Identificador [i] (linha 5)
                Operacao [*] (linha 5)
                  Identificador [i] (linha 5)
                  Literal [2] : int (linha 5)
```

---

## 8\. Resumo

| Aspecto | Descrição |
| :---- | :---- |
| **Definição** | Representação hierárquica abstrata do código-fonte |
| **Estrutura** | Nós com ponteiros child (filho) e next (irmão) |
| **21 tipos de nós** | Program, Class, Method, If, Binary, Literal, etc. |
| **Arquivos** | `ast.h` (definições), `ast.c` (funções), `parser.c` (construção) |
| **Construção** | Durante o parsing, recursivamente |
| **Uso** | Base para análise semântica |
| **Liberação** | Iterativa (evita stack overflow) |

A AST é o **núcleo central** do compilador, servindo como ponte entre a análise sintática (que a constrói) e a análise semântica (que a percorre para verificar regras).

---

**Documento gerado para o Compilador Java Didático**  
Disciplina: Compiladores  
Versão: 1.0