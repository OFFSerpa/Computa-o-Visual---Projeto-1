#include <stdio.h>
#include <stdlib.h>
#include "gui.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: %s <image_file>\n", argv[0]);
        printf("Supported formats: PNG, JPG, JPEG, BMP, GIF, TIF, TIFF\n");
        return 1;
    }
    
    GUIState gui_state;
    
    // Inicializa a GUI
    if (!gui_init(&gui_state)) {
        fprintf(stderr, "Failed to initialize GUI\n");
        return 1;
    }
    
    // Carrega a imagem
    if (!gui_load_image(&gui_state, argv[1])) {
        fprintf(stderr, "Failed to load image: %s\n", argv[1]);
        gui_cleanup(&gui_state);
        return 1;
    }
    
    printf("Image loaded successfully: %s\n", argv[1]);
    printf("Press 'S' to save current image as output_image.png\n");
    printf("Click the button in the histogram window to toggle equalization\n");
    
    // Roda a GUI
    gui_run(&gui_state);
    
    // Limpeza
    gui_cleanup(&gui_state);
    
    printf("Program completed successfully.\n");
    return 0;
}
