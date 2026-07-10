// processador.cpp
//
// Responsável por ABRIR o segmento de memória compartilhada já criado
// pelo "escritor", esperar (via semáforo) que chegue um texto novo,
// aplicar transformações nesse texto (maiúsculas, inversão, contagens)
// e devolver o resultado na própria memória compartilhada.
//
// Compilar (ou usar o Makefile): g++ -std=c++17 -o processador processador.cpp -lrt -lpthread

#include <cstdio>
#include <cstring>
#include <cctype>
#include <iostream>
#include <string>
#include <algorithm>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "comum.h"

// Aplica as transformações no texto e preenche as estatísticas na memória compartilhada
static void processar_texto(MemoriaCompartilhada *mem) {
    std::string texto(mem->texto_original);

    // Conta palavras (sequências separadas por espaço) e vogais
    int palavras = 0;
    int vogais = 0;
    bool dentro_de_palavra = false;

    for (unsigned char c : texto) {
        if (std::isspace(c)) {
            dentro_de_palavra = false;
        } else {
            if (!dentro_de_palavra) {
                palavras++;
                dentro_de_palavra = true;
            }
            char minuscula = std::tolower(c);
            if (minuscula == 'a' || minuscula == 'e' || minuscula == 'i' ||
                minuscula == 'o' || minuscula == 'u') {
                vogais++;
            }
        }
    }

    // Gera a versão do texto: tudo em maiúsculas e depois invertida
    std::string maiuscula = texto;
    std::transform(maiuscula.begin(), maiuscula.end(), maiuscula.begin(),
                    [](unsigned char c) { return std::toupper(c); });

    std::string invertida(maiuscula.rbegin(), maiuscula.rend());

    // Escreve o resultado de volta na memória compartilhada
    strncpy(mem->texto_processado, invertida.c_str(), TAM_TEXTO - 1);
    mem->texto_processado[TAM_TEXTO - 1] = '\0';

    mem->contagem_palavras = palavras;
    mem->contagem_caracteres = static_cast<int>(texto.size());
    mem->contagem_vogais = vogais;
}

int main() {
    std::cout << "=== PROCESSADOR ===\n";
    std::cout << "Aguardando o escritor criar a memória compartilhada...\n";

    // Tenta abrir a memória compartilhada (o escritor precisa criá-la primeiro).
    // Faz algumas tentativas com pequena espera, caso o escritor ainda não tenha iniciado.
    int fd = -1;
    for (int tentativa = 0; tentativa < 20; tentativa++) {
        fd = shm_open(NOME_MEMORIA, O_RDWR, 0666);
        if (fd != -1) break;
        usleep(300000); // 0.3s
    }

    if (fd == -1) {
        perror("shm_open (processador) - o escritor foi iniciado primeiro?");
        return 1;
    }

    void *endereco = mmap(nullptr, sizeof(MemoriaCompartilhada),
                           PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (endereco == MAP_FAILED) {
        perror("mmap (processador)");
        close(fd);
        return 1;
    }

    MemoriaCompartilhada *mem = static_cast<MemoriaCompartilhada *>(endereco);

    std::cout << "Conectado à memória compartilhada. Aguardando textos...\n\n";

    while (true) {
        // Espera até o escritor sinalizar que há texto novo (ou que deve finalizar)
        sem_wait(&mem->sem_texto_pronto);

        if (mem->finalizar) {
            std::cout << "Sinal de encerramento recebido. Finalizando processador.\n";
            break;
        }

        std::cout << "Texto recebido : " << mem->texto_original << "\n";
        processar_texto(mem);
        std::cout << "Texto enviado  : " << mem->texto_processado << "\n\n";

        // Avisa o escritor que o resultado já está pronto
        sem_post(&mem->sem_resultado_pronto);
    }

    munmap(endereco, sizeof(MemoriaCompartilhada));
    close(fd);

    std::cout << "Processador finalizado.\n";
    return 0;
}
