# Makefile для компиляции MPI программы
# Task 7: Неблокирующие операции передачи данных

# Компилятор MPI (обертка над g++)
CXX = mpic++

# Флаги компиляции
CXXFLAGS = -O3 -Wall -Wextra -std=c++11

# Директории
BIN_DIR = bin
SRC_DIR = .

# Исходные файлы и бинарники
TARGET = $(BIN_DIR)/task7_nonblocking
SOURCE = $(SRC_DIR)/task7_nonblocking.cpp

# Цель по умолчанию
.PHONY: all
all: $(TARGET)

# Правило компиляции
$(TARGET): $(SOURCE) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $<
	@echo "✓ Compilation successful: $@"

# Создание директории bin, если её нет
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Очистка скомпилированных файлов
.PHONY: clean
clean:
	rm -rf $(BIN_DIR)
	@echo "✓ Cleaned binary directory"

# Пересборка (clean + all)
.PHONY: rebuild
rebuild: clean all

# Справка
.PHONY: help
help:
	@echo "Makefile для MPI Task 7"
	@echo ""
	@echo "Доступные команды:"
	@echo "  make          - Скомпилировать программу"
	@echo "  make all      - То же, что и make"
	@echo "  make clean    - Удалить скомпилированные файлы"
	@echo "  make rebuild  - Пересобрать (clean + all)"
	@echo "  make help     - Показать эту справку"
	@echo ""
	@echo "Пример использования:"
	@echo "  make"
	@echo "  mpirun -np 4 ./bin/task7_nonblocking blocking ring 1000 1024 100"