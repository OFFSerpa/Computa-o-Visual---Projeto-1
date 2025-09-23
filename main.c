#include <stdio.h>
#include <stdlib.h>
#include "gui.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Uso: %s <image_file>\n", argv[0]);
        printf("Formatos suportados: PNG, JPG, JPEG, BMP, GIF, TIF, TIFF\n");
        return 1;
    }
    
    GUIState gui_state;
    
    // Inicializa a GUI
    if (!gui_init(&gui_state)) {
        fprintf(stderr, "Falha ao iniciar GUI\n");
        return 1;
    }
    
    // Carrega a imagem
    if (!gui_load_image(&gui_state, argv[1])) {
        fprintf(stderr, "Falha ao carregar imagem: %s\n", argv[1]);
        gui_cleanup(&gui_state);
        return 1;
    }
    
    printf("Imagem carregada com suceso: %s\n", argv[1]);
    printf("Pressione S para salvar a imagem como: output_image.png\n");
    printf("Aperte o botão na tela do histograma para alterar o modo\n");
    
    // Roda a GUI
    gui_run(&gui_state);
    
    // Limpeza
    gui_cleanup(&gui_state);
    
    printf("Programa concluido com sucesso.\n");
    return 0;
}
