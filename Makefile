# Detect OS
ifeq ($(OS),Windows_NT)
    # Windows settings
    CC = gcc
    CFLAGS = -Wall -Wextra -std=c99 -g
    LIBS = -lmingw32 -lSDL3 -lSDL3_image -lSDL3_ttf
    TARGET_EXT = .exe
    RM = del /Q
    MKDIR = mkdir
    SEP = \\
else
    # Unix/Linux/macOS settings
    CC = gcc
    CFLAGS = -Wall -Wextra -std=c99 -g
    LIBS = -lSDL3 -lSDL3_image -lSDL3_ttf
    TARGET_EXT =
    RM = rm -rf
    MKDIR = mkdir -p
    SEP = /
    
    # Check if we're on macOS and add Homebrew paths
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
        # macOS with Homebrew paths
        HOMEBREW_PREFIX := $(shell brew --prefix)
        CFLAGS += -I$(HOMEBREW_PREFIX)/include
        LIBS := -L$(HOMEBREW_PREFIX)/lib $(LIBS)
    endif
endif

# Directories
SRCDIR = .
OBJDIR = obj
BINDIR = bin

# Source files
SOURCES = main.c image_loader.c image_analysis.c gui.c
OBJECTS = $(SOURCES:%.c=$(OBJDIR)$(SEP)%.o)
TARGET = $(BINDIR)$(SEP)image_loader_demo$(TARGET_EXT)

# Default target
all: directories $(TARGET)

# Create necessary directories
directories:
ifeq ($(OS),Windows_NT)
	@if not exist "$(OBJDIR)" $(MKDIR) "$(OBJDIR)"
	@if not exist "$(BINDIR)" $(MKDIR) "$(BINDIR)"
	@if not exist "fonts" $(MKDIR) "fonts"
else
	@$(MKDIR) $(OBJDIR) $(BINDIR) fonts
endif

# Build the main executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LIBS)
	@echo "Build complete: $(TARGET)"

# Compile source files to object files
ifeq ($(OS),Windows_NT)
$(OBJDIR)$(SEP)%.o: $(SRCDIR)$(SEP)%.c
	$(CC) $(CFLAGS) -c $< -o $@
else
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@
endif

# Clean build artifacts
clean:
ifeq ($(OS),Windows_NT)
	@if exist "$(OBJDIR)" rmdir /S /Q "$(OBJDIR)"
	@if exist "$(BINDIR)" rmdir /S /Q "$(BINDIR)"
else
	$(RM) $(OBJDIR) $(BINDIR)
endif
	@echo "Clean complete"

# Install SDL3 and SDL3_image (Windows with MSYS2/MinGW)
install-deps-windows:
	pacman -S mingw-w64-x86_64-SDL3 mingw-w64-x86_64-SDL3_image mingw-w64-x86_64-SDL3_ttf

# Install using vcpkg (Windows alternative)
install-deps-vcpkg:
	vcpkg install sdl3 sdl3-image sdl3-ttf

# Install SDL3 and SDL3_image (Ubuntu/Debian)
install-deps-ubuntu:
	sudo apt-get update
	sudo apt-get install libsdl3-dev libsdl3-image-dev libsdl3-ttf-dev

# Install SDL3 and SDL3_image (macOS with Homebrew)
install-deps-macos:
	brew install sdl3 sdl3_image sdl3_ttf

# Install SDL3 and SDL3_image (Arch Linux)
install-deps-arch:
	sudo pacman -S sdl3 sdl3_image sdl3_ttf

# Run the program with a test image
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