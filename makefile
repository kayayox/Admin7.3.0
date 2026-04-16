# Compiladores
CC = gcc
CXX = g++
AR = ar
RM = rm -f

# Flags
CFLAGS = -Wall -Wextra -O2 -Iinclude -Isrc -Isrc/core -Isrc/nlp -Isrc/db -Isrc/dialogue -Isrc/reasoning -D_GNU_SOURCE
CXXFLAGS = -Wall -Wextra -O2 -std=c++11 -Iinclude -Isrc -Isrc/core -Isrc/nlp -Isrc/db -Isrc/dialogue -Isrc/reasoning
LDFLAGS = -lm -lsqlite3

# FastText
FASTTEXT_INC = -I/usr/local/include/fasttext
FASTTEXT_LIB = -L/usr/local/lib -lfasttext
CXXFLAGS += $(FASTTEXT_INC)
LDFLAGS += $(FASTTEXT_LIB)

# Directorios de objetos
OBJDIR = obj
SOURCES_C = $(wildcard src/core/*.c src/nlp/*.c src/db/*.c src/dialogue/*.c src/reasoning/*.c src/*.c)
SOURCES_CPP = $(wildcard src/nlp/*.cpp)
OBJECTS_C = $(patsubst src/%.c, $(OBJDIR)/%.o, $(SOURCES_C))
OBJECTS_CPP = $(patsubst src/%.cpp, $(OBJDIR)/%.o, $(SOURCES_CPP))
OBJECTS = $(OBJECTS_C) $(OBJECTS_CPP)
TARGET = aprendizaje

# Regla principal
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) -o $@ $^ $(LDFLAGS)

# Compilar archivos C
$(OBJDIR)/%.o: src/%.c | $(OBJDIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Compilar archivos C++
$(OBJDIR)/%.o: src/%.cpp | $(OBJDIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Crear directorio de objetos
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Limpiar
clean:
	$(RM) -r $(OBJDIR) $(TARGET)

# Instalar dependencias (ejemplo para Ubuntu)
deps:
	sudo apt-get install libsqlite3-dev libfasttext-dev

.PHONY: all clean deps
