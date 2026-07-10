// escritor.cpp
//
// Responsável por CRIAR o segmento de memória compartilhada, inicializar
// os semáforos que sincronizam os dois processos, e então ficar lendo
// linhas de texto do teclado, colocando cada linha na memória compartilhada
// para que o programa "processador" a transforme.
//
// Compilar (ou usar o Makefile): g++ -std=c++17 -o escritor escritor.cpp -lrt -lpthread

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <string>

#include <fcntl.h>      // O_CREAT, O_RDWR
#include <sys/mman.h>   // mmap, shm_open
#include <sys/stat.h>   // permissões
#include <unistd.h>     // ftruncate, close

#include "comum.h"

int main() {
    // 1) Remove qualquer memória compartilhada antiga com o mesmo nome,
    //    para começar sempre do zero (evita "lixo" de execuções anteriores).
    shm_unlink(NOME_MEMORIA);

    // 2) Cria o objeto de memória compartilhada.
    int fd = shm_open(NOME_MEMORIA, O_CREAT | O_RDWR, 0666);
    if (fd == -1) {
        perror("shm_open (escritor)");
        return 1;
    }

    // 3) Define o tamanho do segmento de memória compartilhada.
    if (ftruncate(fd, sizeof(MemoriaCompartilhada)) == -1) {
        perror("ftruncate");
        close(fd);
        return 1;
    }

    // 4) Mapeia o segmento para o espaço de endereçamento deste processo.
    void *endereco = mmap(nullptr, sizeof(MemoriaCompartilhada),
                           PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (endereco == MAP_FAILED) {
        perror("mmap (escritor)");
        close(fd);
        return 1;
    }

    MemoriaCompartilhada *mem = static_cast<MemoriaCompartilhada *>(endereco);

    // 5) Inicializa os semáforos DENTRO da memória compartilhada.
    //    O segundo argumento de sem_init = 1 indica que o semáforo é
    //    compartilhado entre PROCESSOS diferentes (não só threads).
    if (sem_init(&mem->sem_texto_pronto, 1, 0) == -1) {
        perror("sem_init sem_texto_pronto");
        return 1;
    }
    if (sem_init(&mem->sem_resultado_pronto, 1, 0) == -1) {
        perror("sem_init sem_resultado_pronto");
        return 1;
    }

    mem->finalizar = false;
    mem->texto_original[0] = '\0';
    mem->texto_processado[0] = '\0';

    std::cout << "=== ESCRITOR ===\n";
    std::cout << "Memória compartilhada criada: " << NOME_MEMORIA << "\n";
    std::cout << "Digite um texto e pressione ENTER para enviar ao processador.\n";
    std::cout << "Digite 'sair' para encerrar os dois programas.\n\n";

    std::string linha;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, linha)) {
            // entrada encerrada (ex: Ctrl+D) -> trata como "sair"
            linha = "sair";
        }

        if (linha == "sair") {
            mem->finalizar = true;
            sem_post(&mem->sem_texto_pronto); // acorda o processador para ele ver finalizar=true
            std::cout << "Encerrando... avisando o processador.\n";
            break;
        }

        // Copia a linha digitada para a área de texto original da memória compartilhada
        strncpy(mem->texto_original, linha.c_str(), TAM_TEXTO - 1);
        mem->texto_original[TAM_TEXTO - 1] = '\0';

        // Avisa o processador que há texto novo
        sem_post(&mem->sem_texto_pronto);

        // Espera o processador terminar de processar
        sem_wait(&mem->sem_resultado_pronto);

        // Mostra o resultado que o processador devolveu
        std::cout << "  Texto processado : " << mem->texto_processado << "\n";
        std::cout << "  Palavras          : " << mem->contagem_palavras << "\n";
        std::cout << "  Caracteres        : " << mem->contagem_caracteres << "\n";
        std::cout << "  Vogais            : " << mem->contagem_vogais << "\n\n";
    }

    // 6) Limpeza: desfaz semáforos, desmapeia e remove o objeto de memória compartilhada.
    sem_destroy(&mem->sem_texto_pronto);
    sem_destroy(&mem->sem_resultado_pronto);
    munmap(endereco, sizeof(MemoriaCompartilhada));
    close(fd);
    shm_unlink(NOME_MEMORIA);

    std::cout << "Escritor finalizado.\n";
    return 0;
}
