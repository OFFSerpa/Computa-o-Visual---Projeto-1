#include "gui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

bool gui_init(GUIState* gui_state) {
    if (!gui_state) {
        return false;
    }
    
    // Inicializa o SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL could not initialize! SDL Error: %s\n", SDL_GetError());
        return false;
    }
    
    // Inicializa o SDL_ttf
    if (!TTF_Init()) {
        fprintf(stderr, "SDL_ttf could not initialize! SDL_ttf Error: %s\n", SDL_GetError());
        SDL_Quit();
        return false;
    }
    
    // Inicializa o "image loader"
    if (!image_loader_init()) {
        fprintf(stderr, "Failed to initialize image loader\n");
        TTF_Quit();
        SDL_Quit();
        return false;
    }
    
    // Inicializa a GUI state
    memset(gui_state, 0, sizeof(GUIState));
    gui_state->running = true;
    gui_state->is_equalized = false;
    gui_state->button_state = BUTTON_STATE_NORMAL;
    
    // Carrega a fonte agrupada primeiro e depois tenta as fontes do sistema como fallback
    gui_state->font = TTF_OpenFont("fonts/DejaVuSans.ttf", 16);
    if (!gui_state->font) {
        printf("Failed to load bundled font! Trying system fonts...\n");
        // Experimenta os caminhos de fonte do sistema como alternativa
        gui_state->font = TTF_OpenFont("/System/Library/Fonts/Arial.ttf", 16);
        if (!gui_state->font) {
            gui_state->font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16);
            if (!gui_state->font) {
                gui_state->font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 16);
                if (!gui_state->font) {
                    gui_state->font = TTF_OpenFont("/System/Library/Fonts/SF-Pro-Display-Regular.otf", 16);
                    if (!gui_state->font) {
                        fprintf(stderr, "Failed to load font! SDL_ttf Error: %s\n", SDL_GetError());
                        fprintf(stderr, "Continuing without font - text will not be displayed\n");
                    }
                }
            }
        }
    }
    
    return true;
}

bool gui_load_image(GUIState* gui_state, const char* image_path) {
    if (!gui_state || !image_path) {
        return false;
    }
    
    // Carrega a Imagem
    ImageLoadError result = load_image(image_path, &gui_state->original_image);
    if (result != IMG_SUCCESS) {
        fprintf(stderr, "Failed to load image: %s\n", get_image_error_string(result));
        return false;
    }
    
    // Conversão para escala de cinza
    if (!get_grayscale_image(&gui_state->original_image, &gui_state->original_grayscale)) {
        fprintf(stderr, "Failed to convert image to grayscale\n");
        free_image_data(&gui_state->original_image);
        return false;
    }
    
    // Copiar para a escala de cinza atual (vamos modificar isso para equalização)
    gui_state->current_grayscale.width = gui_state->original_grayscale.width;
    gui_state->current_grayscale.height = gui_state->original_grayscale.height;
    gui_state->current_grayscale.data_size = gui_state->original_grayscale.data_size;
    gui_state->current_grayscale.source_filename = NULL; // Não copie o ponteiro do nome do arquivo
    gui_state->current_grayscale.pixels = malloc(gui_state->current_grayscale.data_size);
    if (!gui_state->current_grayscale.pixels) {
        fprintf(stderr, "Failed to allocate memory for current grayscale image\n");
        free_grayscale_image(&gui_state->original_grayscale);
        free_image_data(&gui_state->original_image);
        return false;
    }
    memcpy(gui_state->current_grayscale.pixels, 
           gui_state->original_grayscale.pixels, 
           gui_state->current_grayscale.data_size);
    
    // Define as dimensões da janela com limites máximos e preservação da proporção
    int max_width = 1200;   // Largura máxima da janela
    int max_height = 800;   // Altura máxima da janela
    
    gui_state->main_window_width = gui_state->original_image.width;
    gui_state->main_window_height = gui_state->original_image.height;
    
    // Reduz a escala se a imagem for muito grande
    if (gui_state->main_window_width > max_width || gui_state->main_window_height > max_height) {
        double scale_x = (double)max_width / gui_state->main_window_width;
        double scale_y = (double)max_height / gui_state->main_window_height;
        double scale = (scale_x < scale_y) ? scale_x : scale_y; // Usa uma escala menor para ajustar ambas as dimensões
        
        gui_state->main_window_width = (int)(gui_state->main_window_width * scale);
        gui_state->main_window_height = (int)(gui_state->main_window_height * scale);
    }
    
    // Criação da janela Principal
    gui_state->main_window = SDL_CreateWindow(
        "Image Viewer",
        gui_state->main_window_width, gui_state->main_window_height,
        SDL_WINDOW_RESIZABLE
    );
    
    // Traz a janela principal para a frente
    if (gui_state->main_window) {
        SDL_RaiseWindow(gui_state->main_window);
    }
    
    if (!gui_state->main_window) {
        fprintf(stderr, "Window could not be created! SDL Error: %s\n", SDL_GetError());
        free_grayscale_image(&gui_state->current_grayscale);
        free_grayscale_image(&gui_state->original_grayscale);
        free_image_data(&gui_state->original_image);
        return false;
    }
    
    // Cria a Janela de Histograma
    gui_state->histogram_window = SDL_CreateWindow(
        "Histogram & Controls",
        HISTOGRAM_WINDOW_WIDTH, HISTOGRAM_WINDOW_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );
    
    // Traz a janela de Histograma para frente
    if (gui_state->histogram_window) {
        SDL_RaiseWindow(gui_state->histogram_window);
    }
    
    if (!gui_state->histogram_window) {
        fprintf(stderr, "Histogram window could not be created! SDL Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(gui_state->main_window);
        free_grayscale_image(&gui_state->current_grayscale);
        free_grayscale_image(&gui_state->original_grayscale);
        free_image_data(&gui_state->original_image);
        return false;
    }
    
    // Cria renderizadores
    gui_state->main_renderer = SDL_CreateRenderer(gui_state->main_window, NULL);
    gui_state->histogram_renderer = SDL_CreateRenderer(gui_state->histogram_window, NULL);
    
    if (!gui_state->main_renderer || !gui_state->histogram_renderer) {
        fprintf(stderr, "Renderer could not be created! SDL Error: %s\n", SDL_GetError());
        if (gui_state->main_renderer) SDL_DestroyRenderer(gui_state->main_renderer);
        if (gui_state->histogram_renderer) SDL_DestroyRenderer(gui_state->histogram_renderer);
        SDL_DestroyWindow(gui_state->main_window);
        SDL_DestroyWindow(gui_state->histogram_window);
        free_grayscale_image(&gui_state->current_grayscale);
        free_grayscale_image(&gui_state->original_grayscale);
        free_image_data(&gui_state->original_image);
        return false;
    }
    
    // Centraliza janelas na tela
    SDL_DisplayID display_id = SDL_GetDisplayForWindow(gui_state->main_window);
    SDL_Rect display_bounds;
    SDL_GetDisplayBounds(display_id, &display_bounds);
    
    int main_x = (display_bounds.w - gui_state->main_window_width) / 2;
    int main_y = (display_bounds.h - gui_state->main_window_height) / 2;
    SDL_SetWindowPosition(gui_state->main_window, main_x, main_y);
    
    int hist_x = main_x + gui_state->main_window_width + 20;
    int hist_y = main_y;
    SDL_SetWindowPosition(gui_state->histogram_window, hist_x, hist_y);
    
    // Certifica-se de que a janela principal esteja na frente após o posicionamento
    SDL_RaiseWindow(gui_state->main_window);
    
    // Calcula o Histograma inicial
    gui_calculate_histogram(&gui_state->current_grayscale, 
                          gui_state->histogram, 
                          &gui_state->avg_intensity, 
                          &gui_state->std_deviation);
    
    return true;
}

void gui_run(GUIState* gui_state) {
    if (!gui_state) {
        return;
    }
    
    SDL_Event event;
    
    while (gui_state->running) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    gui_state->running = false;
                    break;
                    
                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_S) {
                        gui_save_image(gui_state);
                    }
                    break;
                    
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP:
                case SDL_EVENT_MOUSE_MOTION:
                    gui_handle_mouse_event(gui_state, &event);
                    break;
            }
        }
        
        // Renderiza janelas
        gui_render_main_window(gui_state);
        gui_render_histogram_window(gui_state);
        
        SDL_Delay(16); // ~60 FPS
    }
}

void gui_render_main_window(GUIState* gui_state) {
    if (!gui_state || !gui_state->main_renderer) {
        return;
    }
    
    // Limpa a tela
    SDL_SetRenderDrawColor(gui_state->main_renderer, 0, 0, 0, 255);
    SDL_RenderClear(gui_state->main_renderer);
    
    // Cria uma textura a partir de uma imagem em tons de cinza
    SDL_Surface* surface = SDL_CreateSurface(gui_state->current_grayscale.width, 
                                           gui_state->current_grayscale.height, 
                                           SDL_PIXELFORMAT_RGB24);
    if (surface) {
        // Converte a escala de cinza para RGB
        Uint8* pixels = (Uint8*)surface->pixels;
        for (int i = 0; i < gui_state->current_grayscale.width * gui_state->current_grayscale.height; i++) {
            Uint8 gray = gui_state->current_grayscale.pixels[i];
            pixels[i * 3] = gray;     // R
            pixels[i * 3 + 1] = gray; // G
            pixels[i * 3 + 2] = gray; // B
        }
        
        SDL_Texture* texture = SDL_CreateTextureFromSurface(gui_state->main_renderer, surface);
        if (texture) {
            // Calcula a escala para ajustar à janela, preservando a proporção
            double scale_x = (double)gui_state->main_window_width / gui_state->current_grayscale.width;
            double scale_y = (double)gui_state->main_window_height / gui_state->current_grayscale.height;
            double scale = (scale_x < scale_y) ? scale_x : scale_y; // Usa uma escala menor para ajustar ambas as dimensões
            
            int scaled_width = (int)(gui_state->current_grayscale.width * scale);
            int scaled_height = (int)(gui_state->current_grayscale.height * scale);
            
            // Centraliza a imagem na janela
            int offset_x = (gui_state->main_window_width - scaled_width) / 2;
            int offset_y = (gui_state->main_window_height - scaled_height) / 2;
            
            SDL_FRect dest_rect = {
                offset_x, offset_y,
                scaled_width, scaled_height
            };
            
            SDL_RenderTexture(gui_state->main_renderer, texture, NULL, &dest_rect);
            SDL_DestroyTexture(texture);
        }
        SDL_DestroySurface(surface);
    }
    
    SDL_RenderPresent(gui_state->main_renderer);
}

void gui_render_histogram_window(GUIState* gui_state) {
    if (!gui_state || !gui_state->histogram_renderer) {
        return;
    }
    
    // Limpa a tela
    SDL_SetRenderDrawColor(gui_state->histogram_renderer, 240, 240, 240, 255);
    SDL_RenderClear(gui_state->histogram_renderer);
    
    // Desenha o Histograma
    int hist_x = 50;
    int hist_y = 50;
    int hist_width = HISTOGRAM_WIDTH;
    int hist_height = HISTOGRAM_HEIGHT;
    
    // Encontra o valor máximo do histograma para a escala
    int max_count = 0;
    for (int i = 0; i < 256; i++) {
        if (gui_state->histogram[i] > max_count) {
            max_count = gui_state->histogram[i];
        }
    }
    
    if (max_count > 0) {
        // Desenha as barras do histograma
        SDL_SetRenderDrawColor(gui_state->histogram_renderer, 100, 150, 200, 255);
        for (int i = 0; i < 256; i++) {
            int bar_height = (int)((double)gui_state->histogram[i] / max_count * hist_height);
            SDL_FRect bar = {
                hist_x + i * hist_width / 256,
                hist_y + hist_height - bar_height,
                hist_width / 256,
                bar_height
            };
            SDL_RenderFillRect(gui_state->histogram_renderer, &bar);
        }
    }
    
    // Desenha as bordas do Histograma
    SDL_SetRenderDrawColor(gui_state->histogram_renderer, 0, 0, 0, 255);
    SDL_FRect border = {hist_x, hist_y, hist_width, hist_height};
    SDL_RenderRect(gui_state->histogram_renderer, &border);
    
    // Desenha o botão
    int button_x = (HISTOGRAM_WINDOW_WIDTH - BUTTON_WIDTH) / 2;
    int button_y = hist_y + hist_height + 30;
    
    // Cores do botão de acordo com o estado atual
    switch (gui_state->button_state) {
        case BUTTON_STATE_NORMAL:
            SDL_SetRenderDrawColor(gui_state->histogram_renderer, 100, 150, 255, 255);
            break;
        case BUTTON_STATE_HOVER:
            SDL_SetRenderDrawColor(gui_state->histogram_renderer, 150, 200, 255, 255);
            break;
        case BUTTON_STATE_PRESSED:
            SDL_SetRenderDrawColor(gui_state->histogram_renderer, 50, 100, 200, 255);
            break;
    }
    
    SDL_FRect button_rect = {button_x, button_y, BUTTON_WIDTH, BUTTON_HEIGHT};
    SDL_RenderFillRect(gui_state->histogram_renderer, &button_rect);
    
    // Bordas do botão
    SDL_SetRenderDrawColor(gui_state->histogram_renderer, 0, 0, 0, 255);
    SDL_RenderRect(gui_state->histogram_renderer, &button_rect);
    
    // Desenha a informação de texto
    if (gui_state->font) {
        char info_text[256];
        snprintf(info_text, sizeof(info_text), 
                "Avg Intensity: %.1f (%s)\nStd Dev: %.1f (%s)",
                gui_state->avg_intensity, 
                gui_get_brightness_classification(gui_state->avg_intensity),
                gui_state->std_deviation,
                gui_get_contrast_classification(gui_state->std_deviation));
        
        SDL_Surface* text_surface = TTF_RenderText_Blended(gui_state->font, info_text, strlen(info_text),
                                                         (SDL_Color){0, 0, 0, 255});
        if (text_surface) {
            SDL_Texture* text_texture = SDL_CreateTextureFromSurface(gui_state->histogram_renderer, text_surface);
            if (text_texture) {
                SDL_FRect text_rect = {10, button_y + BUTTON_HEIGHT + 20, text_surface->w, text_surface->h};
                SDL_RenderTexture(gui_state->histogram_renderer, text_texture, NULL, &text_rect);
                SDL_DestroyTexture(text_texture);
            }
            SDL_DestroySurface(text_surface);
        }
        
        // Texto do Botão
        const char* button_text = gui_state->is_equalized ? "Original" : "Equalize";
        SDL_Surface* button_text_surface = TTF_RenderText_Blended(gui_state->font, button_text, strlen(button_text),
                                                                (SDL_Color){255, 255, 255, 255});
        if (button_text_surface) {
            SDL_Texture* button_text_texture = SDL_CreateTextureFromSurface(gui_state->histogram_renderer, button_text_surface);
            if (button_text_texture) {
                SDL_FRect button_text_rect = {
                    button_x + (BUTTON_WIDTH - button_text_surface->w) / 2,
                    button_y + (BUTTON_HEIGHT - button_text_surface->h) / 2,
                    button_text_surface->w,
                    button_text_surface->h
                };
                SDL_RenderTexture(gui_state->histogram_renderer, button_text_texture, NULL, &button_text_rect);
                SDL_DestroyTexture(button_text_texture);
            }
            SDL_DestroySurface(button_text_surface);
        }
    }
    
    SDL_RenderPresent(gui_state->histogram_renderer);
}

void gui_calculate_histogram(const GrayscaleImage* grayscale_image, 
                           int histogram[256], 
                           double* avg_intensity, 
                           double* std_deviation) {
    if (!grayscale_image || !histogram || !avg_intensity || !std_deviation) {
        return;
    }
    
    // Inicializa o Histograma
    memset(histogram, 0, 256 * sizeof(int));
    
    // Calcula o histograma e a média
    double sum = 0.0;
    int total_pixels = grayscale_image->width * grayscale_image->height;
    
    for (int i = 0; i < total_pixels; i++) {
        Uint8 pixel_value = grayscale_image->pixels[i];
        histogram[pixel_value]++;
        sum += pixel_value;
    }
    
    *avg_intensity = sum / total_pixels;
    
    // Calcula o desvio padrão
    double variance_sum = 0.0;
    for (int i = 0; i < total_pixels; i++) {
        double diff = grayscale_image->pixels[i] - *avg_intensity;
        variance_sum += diff * diff;
    }
    *std_deviation = sqrt(variance_sum / total_pixels);
}

void gui_equalize_histogram(GUIState* gui_state) {
    if (!gui_state || gui_state->is_equalized) {
        return;
    }
    
    // Calcula a função de distribuição cumulativa
    int cdf[256];
    int total_pixels = gui_state->current_grayscale.width * gui_state->current_grayscale.height;
    
    cdf[0] = gui_state->histogram[0];
    for (int i = 1; i < 256; i++) {
        cdf[i] = cdf[i-1] + gui_state->histogram[i];
    }
    
    // Aplica a equalização do Histograma
    for (int i = 0; i < total_pixels; i++) {
        Uint8 old_value = gui_state->current_grayscale.pixels[i];
        Uint8 new_value = (Uint8)((double)cdf[old_value] / total_pixels * 255);
        gui_state->current_grayscale.pixels[i] = new_value;
    }
    
    gui_state->is_equalized = true;
    
    // Recalcula o Histograma
    gui_calculate_histogram(&gui_state->current_grayscale, 
                          gui_state->histogram, 
                          &gui_state->avg_intensity, 
                          &gui_state->std_deviation);
}

void gui_revert_image(GUIState* gui_state) {
    if (!gui_state || !gui_state->is_equalized) {
        return;
    }
    
    // Copia a escala de cinza original de volta para a atual
    memcpy(gui_state->current_grayscale.pixels, 
           gui_state->original_grayscale.pixels, 
           gui_state->current_grayscale.data_size);
    
    gui_state->is_equalized = false;
    
    // Recalcula o Histograma
    gui_calculate_histogram(&gui_state->current_grayscale, 
                          gui_state->histogram, 
                          &gui_state->avg_intensity, 
                          &gui_state->std_deviation);
}

bool gui_save_image(GUIState* gui_state) {
    if (!gui_state) {
        return false;
    }
    
    return save_grayscale_image(&gui_state->current_grayscale, "output_image.png");
}

void gui_handle_mouse_event(GUIState* gui_state, const SDL_Event* event) {
    if (!gui_state || !event) {
        return;
    }
    
    // Verifica se o mouse está sobre a janela do histograma
    SDL_WindowID window_id = SDL_GetWindowID(gui_state->histogram_window);
    if (event->button.windowID != window_id && event->motion.windowID != window_id) {
        return;
    }
    
    int mouse_x, mouse_y;
    if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_BUTTON_UP) {
        mouse_x = event->button.x;
        mouse_y = event->button.y;
    } else {
        mouse_x = event->motion.x;
        mouse_y = event->motion.y;
    }
    
    // Posição do botão
    int button_x = (HISTOGRAM_WINDOW_WIDTH - BUTTON_WIDTH) / 2;
    int button_y = 50 + HISTOGRAM_HEIGHT + 30;
    
    // Verifica se o mouse está sobre o botão
    bool mouse_over_button = (mouse_x >= button_x && mouse_x <= button_x + BUTTON_WIDTH &&
                             mouse_y >= button_y && mouse_y <= button_y + BUTTON_HEIGHT);
    
    switch (event->type) {
        case SDL_EVENT_MOUSE_MOTION:
            if (mouse_over_button) {
                gui_state->button_state = BUTTON_STATE_HOVER;
            } else {
                gui_state->button_state = BUTTON_STATE_NORMAL;
            }
            break;
            
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (mouse_over_button && event->button.button == SDL_BUTTON_LEFT) {
                gui_state->button_state = BUTTON_STATE_PRESSED;
                gui_state->button_pressed = true;
            }
            break;
            
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (gui_state->button_pressed && event->button.button == SDL_BUTTON_LEFT) {
                // Funciona apenas se o mouse estiver sobre o botão
                if (mouse_over_button) {
                    // Começa a Equalização
                    if (gui_state->is_equalized) {
                        gui_revert_image(gui_state);
                    } else {
                        gui_equalize_histogram(gui_state);
                    }
                }
                gui_state->button_pressed = false;
            }
            gui_state->button_state = mouse_over_button ? BUTTON_STATE_HOVER : BUTTON_STATE_NORMAL;
            break;
    }
}

const char* gui_get_brightness_classification(double avg_intensity) {
    if (avg_intensity < 85) {
        return "Dark";
    } else if (avg_intensity < 170) {
        return "Medium";
    } else {
        return "Bright";
    }
}

const char* gui_get_contrast_classification(double std_deviation) {
    if (std_deviation < 30) {
        return "Low";
    } else if (std_deviation < 60) {
        return "Medium";
    } else {
        return "High";
    }
}

void gui_cleanup(GUIState* gui_state) {
    if (!gui_state) {
        return;
    }
    
    // Libera as imagens em escala cinza, caso elas tenham dados válidos
    if (gui_state->current_grayscale.pixels) {
        free_grayscale_image(&gui_state->current_grayscale);
        memset(&gui_state->current_grayscale, 0, sizeof(GrayscaleImage));
    }
    if (gui_state->original_grayscale.pixels) {
        free_grayscale_image(&gui_state->original_grayscale);
        memset(&gui_state->original_grayscale, 0, sizeof(GrayscaleImage));
    }
    
    // Libera a imagem original caso ela tenha dados válidos
    if (gui_state->original_image.surface) {
        free_image_data(&gui_state->original_image);
        memset(&gui_state->original_image, 0, sizeof(ImageData));
    }
    
    // Destroi os renderizadores
    if (gui_state->main_renderer) {
        SDL_DestroyRenderer(gui_state->main_renderer);
        gui_state->main_renderer = NULL;
    }
    if (gui_state->histogram_renderer) {
        SDL_DestroyRenderer(gui_state->histogram_renderer);
        gui_state->histogram_renderer = NULL;
    }
    
    // Destroi as janelas
    if (gui_state->main_window) {
        SDL_DestroyWindow(gui_state->main_window);
        gui_state->main_window = NULL;
    }
    if (gui_state->histogram_window) {
        SDL_DestroyWindow(gui_state->histogram_window);
        gui_state->histogram_window = NULL;
    }
    
    // Fecha a fonte
    if (gui_state->font) {
        TTF_CloseFont(gui_state->font);
        gui_state->font = NULL;
    }
    
    // Cleanup systems
    image_loader_cleanup();
    TTF_Quit();
    SDL_Quit();
}
