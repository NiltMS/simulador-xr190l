CXX = g++
CXXFLAGS = -std=c++17 -O2 -pthread -Iinclude -Iexternal

ifeq ($(OS),Windows_NT)
	TARGET = simulador_backend.exe
	LDFLAGS = -lws2_32
else
	TARGET = simulador_backend
	LDFLAGS =
endif

SRCS = src/main.cpp src/SimuladorXR190L.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -f simulador_backend simulador_backend.exe