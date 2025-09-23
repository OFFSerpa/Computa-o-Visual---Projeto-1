# Detect OS
ifeq ($(OS),Windows_NT)
    # Confugurações para Windows
    CC = gcc
    CFLAGS = -Wall -Wextra -std=c99 -g
    LIBS = -lmingw32 -lSDL3 -lSDL3_image -lSDL3_ttf
    TARGET_EXT = .exe
    RM = del /Q
    MKDIR = mkdir
    SEP = \\
else
    # Configurações para Unix/Linux/macOS
    CC = gcc
    CFLAGS = -Wall -Wextra -std=c99 -g
    LIBS = -lSDL3 -lSDL3_image -lSDL3_ttf
    TARGET_EXT =
    RM = rm -rf
    MKDIR = mkdir -p
    SEP = /
    
    # Verifica se estamos no macOS e adiciona caminhos do Homebrew
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
        # macOS with Homebrew paths
        HOMEBREW_PREFIX := $(shell brew --prefix)
        CFLAGS += -I$(HOMEBREW_PREFIX)/include
        LIBS := -L$(HOMEBREW_PREFIX)/lib $(LIBS)
    endif
endif

# Diretórios
SRCDIR = .
OBJDIR = obj
BINDIR = bin

# Arquivos de origem
SOURCES = main.c image_loader.c image_analysis.c gui.c
OBJECTS = $(SOURCES:%.c=$(OBJDIR)$(SEP)%.o)
TARGET = $(BINDIR)$(SEP)image_loader_demo$(TARGET_EXT)

# Alvo padrão
all: directories $(TARGET)

# Cria os diretórios necessários 
directories:
ifeq ($(OS),Windows_NT)
	@if not exist "$(OBJDIR)" $(MKDIR) "$(OBJDIR)"
	@if not exist "$(BINDIR)" $(MKDIR) "$(BINDIR)"
	@if not exist "fonts" $(MKDIR) "fonts"
else
	@$(MKDIR) $(OBJDIR) $(BINDIR) fonts
endif

# Constrói a main
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LIBS)
	@echo "Build complete: $(TARGET)"

# Compila arquivos de origem em arquivos de objeto
ifeq ($(OS),Windows_NT)
$(OBJDIR)$(SEP)%.o: $(SRCDIR)$(SEP)%.c
	$(CC) $(CFLAGS) -c $< -o $@
else
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@
endif

# Limpa artefatos de construção
clean:
ifeq ($(OS),Windows_NT)
	@if exist "$(OBJDIR)" rmdir /S /Q "$(OBJDIR)"
	@if exist "$(BINDIR)" rmdir /S /Q "$(BINDIR)"
else
	$(RM) $(OBJDIR) $(BINDIR)
endif
	@echo "Clean complete"

# Instala SDL3 e SDL3_image (Windows com MSYS2/MinGW)
install-deps-windows:
	pacman -S mingw-w64-x86_64-SDL3 mingw-w64-x86_64-SDL3_image mingw-w64-x86_64-SDL3_ttf

# Instala usando vcpkg (alternativa para Windows)
install-deps-vcpkg:
	vcpkg install sdl3 sdl3-image sdl3-ttf

# Instala SDL3 e SDL3_image (Ubuntu/Debian)
install-deps-ubuntu:
	sudo apt-get update
	sudo apt-get install libsdl3-dev libsdl3-image-dev libsdl3-ttf-dev

# Instala SDL3 e SDL3_image (macOS com Homebrew)
install-deps-macos:
	brew install sdl3 sdl3_image sdl3_ttf

# Instala SDL3 ae SDL3_image (Arch Linux)
install-deps-arch:
	sudo pacman -S sdl3 sdl3_image sdl3_ttf

# Roda o programa com uma imagem de teste
test: $(TARGET)
	@echo "Running with test image (if available)..."
ifeq ($(OS),Windows_NT)
	@if exist "images\test.png" ( $(TARGET) images\test.png ) else if exist "images\flowers.jpg" ( $(TARGET) images\flowers.jpg ) else if exist "images\bear.png" ( $(TARGET) images\bear.png ) else ( echo No test image found. Usage: $(TARGET) ^<image_file^> )
else
	@if [ -f "images/test.png" ]; then \
		./$(TARGET) images/test.png; \
	elif [ -f "images/flowers.jpg" ]; then \
		./$(TARGET) images/flowers.jpg; \
	elif [ -f "images/bear.png" ]; then \
		./$(TARGET) images/bear.png; \
	else \
		echo "No test image found in images/ directory."; \
		echo "Usage: ./$(TARGET) <image_file>"; \
		echo "Available images:"; \
		@ls images/ 2>/dev/null || echo "  No images directory found"; \
	fi
endif

# Debug build
debug: CFLAGS += -DDEBUG -g3
debug: clean all

# Release build
release: CFLAGS += -O3 -DNDEBUG
release: clean all

# Help target
help:
	@echo "Available targets:"
	@echo "  all              - Build the project (default)"
	@echo "  clean            - Remove build artifacts"
	@echo "  test             - Build and run with test image"
	@echo "  debug            - Build debug version"
	@echo "  release          - Build optimized release version"
	@echo "  install-deps-windows - Install SDL3 dependencies using MSYS2/MinGW"
	@echo "  install-deps-vcpkg   - Install SDL3 dependencies using vcpkg"
	@echo "  install-deps-ubuntu  - Install SDL3 dependencies for Ubuntu/Debian"
	@echo "  help             - Show this help message"

.PHONY: all clean directories test debug release help install-deps-windows install-deps-vcpkg install-deps-ubuntu install-deps-macos install-deps-arch
