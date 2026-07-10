CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LDFLAGS = -lrt -lpthread

all: escritor processador

escritor: escritor.cpp comum.h
	$(CXX) $(CXXFLAGS) -o escritor escritor.cpp $(LDFLAGS)

processador: processador.cpp comum.h
	$(CXX) $(CXXFLAGS) -o processador processador.cpp $(LDFLAGS)

clean:
	rm -f escritor processador
	rm -f /dev/shm/mc_texto_compartilhado

.PHONY: all clean
