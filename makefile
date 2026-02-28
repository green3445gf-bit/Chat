# Компилятор
CXX = g++

# Флаги компиляции
# -std=c++17: современный стандарт
# -O2: оптимизация
# -Wall: предупреждения
# -lws2_32: библиотека сокетов Windows
# -pthread: поддержка потоков
CXXFLAGS = -std=c++17 -O2 -Wall -lws2_32 -pthread

# Целевые файлы
TARGETS = server.exe client.exe

# Правила сборки
all: $(TARGETS)

server.exe: server.cpp
	$(CXX) server.cpp $(CXXFLAGS) -o $@

client.exe: client.cpp
	$(CXX) client.cpp $(CXXFLAGS) -o $@

# Очистка
clean:
	del *.exe

.PHONY: all clean