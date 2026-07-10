# Memória Compartilhada para Manipulação de Texto (C++)

Projeto com **dois programas em C++** que se comunicam através de **memória
compartilhada POSIX** (`shm_open`/`mmap`) para manipular texto entre processos.

## Como funciona

| Programa       | Papel                                                                 |
|----------------|------------------------------------------------------------------------|
| `escritor`     | Cria a memória compartilhada, lê texto digitado pelo usuário e o envia |
| `processador`  | Conecta-se à memória compartilhada, transforma o texto e devolve o resultado |

Os dois processos enxergam **a mesma região de memória física**, mapeada em
uma struct (`MemoriaCompartilhada`, definida em `comum.h`) que contém:

- `sem_texto_pronto` / `sem_resultado_pronto`: **semáforos POSIX** (`sem_t`)
  criados diretamente dentro da memória compartilhada (com `pshared=1`), usados
  para sincronizar quem escreve e quem lê, evitando condição de corrida;
- `texto_original` / `texto_processado`: os buffers de texto trocados entre os processos;
- `finalizar`: flag para os dois programas encerrarem de forma coordenada;
- contadores de palavras, caracteres e vogais calculados pelo `processador`.

### Fluxo de execução

```
 escritor                          memória compartilhada                 processador
    │                                       │                                  │
    │  cria shm + semáforos                 │                                  │
    │──────────────────────────────────────>│                                  │
    │                                       │<─────────────────────────────────│ abre shm existente
    │  usuário digita texto                 │                                  │
    │  grava em texto_original              │                                  │
    │  sem_post(texto_pronto) ──────────────>│─────────────────────────────────>│ sem_wait(texto_pronto)
    │  sem_wait(resultado_pronto)           │                                  │  processa (maiúsculas,
    │                                       │                                  │  inverte, conta palavras/vogais)
    │                                       │<─────────────────────────────────│ grava em texto_processado
    │<───────────────────────────────────── │<─────────────────────────────────│ sem_post(resultado_pronto)
    │  lê texto_processado e imprime        │                                  │
```

O `processador` **não conhece** o `escritor` via ponteiros ou sockets — toda a
comunicação acontece porque ambos leem/escrevem na mesma área de memória.

### Transformações aplicadas pelo `processador`

Para cada texto recebido, o processador:

1. Converte para **maiúsculas**;
2. **Inverte** a ordem dos caracteres;
3. Conta **palavras**, **caracteres** e **vogais**.

(É só um exemplo didático — fique à vontade para trocar por outra manipulação,
como remover acentos, contar frequência de letras, criptografar com César etc.
Basta editar a função `processar_texto` em `processador.cpp`.)

## Compilando

Requer `g++` com suporte a C++17, e as bibliotecas `librt` e `pthread`
(padrão em qualquer distribuição Linux).

```bash
make
```

Isso gera dois executáveis: `escritor` e `processador`.

## Executando

Abra **dois terminais** na pasta do projeto.

**Terminal 1 — inicie o escritor primeiro** (ele quem cria a memória compartilhada):

```bash
./escritor
```

**Terminal 2 — inicie o processador:**

```bash
./processador
```

Se o processador for iniciado antes do escritor, ele espera automaticamente
(faz algumas tentativas de conexão) até a memória compartilhada existir.

No terminal do `escritor`, digite qualquer texto e pressione ENTER — o
resultado processado aparece logo em seguida, no próprio terminal do
escritor. Digite `sair` para encerrar os dois programas de forma limpa.

### Exemplo de sessão

```
Terminal 1 (escritor)                      Terminal 2 (processador)
> ola mundo                                 Texto recebido : ola mundo
  Texto processado : ODNUM ALO              Texto enviado  : ODNUM ALO
  Palavras         : 2
  Caracteres       : 9
  Vogais           : 4

> sair                                      Sinal de encerramento recebido.
Escritor finalizado.                        Processador finalizado.
```

## Limpeza manual (se necessário)

Se algum processo for encerrado abruptamente (ex: `kill -9`) e deixar a
memória compartilhada "presa" no sistema, remova manualmente com:

```bash
make clean
```

ou diretamente:

```bash
rm -f /dev/shm/mc_texto_compartilhado
```

## Estrutura dos arquivos

```
memoria-compartilhada-texto/
├── comum.h          # struct MemoriaCompartilhada + semáforos (compartilhado pelos dois programas)
├── escritor.cpp      # cria a memória compartilhada e envia texto do usuário
├── processador.cpp   # conecta na memória, transforma o texto e devolve o resultado
├── Makefile          # compila os dois programas
└── README.md
```
