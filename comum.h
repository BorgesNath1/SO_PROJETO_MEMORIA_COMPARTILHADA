#ifndef COMUM_H
#define COMUM_H

#include <semaphore.h>

// Nome do objeto de memória compartilhada POSIX (precisa começar com '/')
#define NOME_MEMORIA "/mc_texto_compartilhado"

// Tamanho máximo (em caracteres) de cada bloco de texto
#define TAM_TEXTO 1024

// Estrutura que fica inteiramente dentro da memória compartilhada.
// Os dois processos (escritor e processador) enxergam exatamente
// os mesmos bytes na mesma posição de memória física.
struct MemoriaCompartilhada {
    sem_t sem_texto_pronto;      // escritor "avisa" o processador: há texto novo
    sem_t sem_resultado_pronto;  // processador "avisa" o escritor: resultado pronto

    bool finalizar;              // sinal para os dois programas encerrarem

    char texto_original[TAM_TEXTO];
    char texto_processado[TAM_TEXTO];

    int contagem_palavras;
    int contagem_caracteres;
    int contagem_vogais;
};

#endif
