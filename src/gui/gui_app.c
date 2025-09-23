#include "gui_app.h"
#include <stdio.h>

bool gui_init(GUIState* gui_state) {
    if (!gui_state) {
        return false;
    }
    
    // Initialize SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL could not initialize! SDL Error: %s\n", SDL_GetError());
        return false;
    }
    
    // Initialize SDL_ttf
    if (!TTF_Init()) {
        fprintf(stderr, "SDL_ttf could not initialize! SDL_ttf Error: %s\n", SDL_GetError());
        SDL_Quit();
        return false;
    }
    
    // Initialize image loader
    if (!image_loader_init()) {
        fprintf(stderr, "Failed to initialize image loader\n");
        TTF_Quit();
        SDL_Quit();
        return false;
    }
    
    // Initialize GUI state
    memset(gui_state, 0, sizeof(GUIState));
    gui_state->running = true;
    gui_state->is_equalized = false;
    gui_state->button_state = BUTTON_STATE_NORMAL;
    
    // Load bundled font first, then try system fonts as fallback
    gui_state->font = TTF_OpenFont("fonts/DejaVuSans.ttf", 16);
    if (!gui_state->font) {
        printf("Failed to load bundled font! Trying system fonts...\n");
        // Try system font paths as fallback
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
    
    // Load the image
    ImageLoadError result = load_image(image_path, &gui_state->original_image);
    if (result != IMG_SUCCESS) {
        fprintf(stderr, "Failed to load image: %s\n", get_image_error_string(result));
        return false;
    }
    
    // Convert to grayscale
    if (!get_grayscale_image(&gui_state->original_image, &gui_state->original_grayscale)) {
        fprintf(stderr, "Failed to convert image to grayscale\n");
        free_image_data(&gui_state->original_image);
        return false;
    }
    
    // Copy to current grayscale (we'll modify this for equalization)
    gui_state->current_grayscale.width = gui_state->original_grayscale.width;
    gui_state->current_grayscale.height = gui_state->original_grayscale.height;
    gui_state->current_grayscale.data_size = gui_state->original_grayscale.data_size;
    gui_state->current_grayscale.source_filename = NULL; // Don't copy the filename pointer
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
    
    // Set window dimensions with maximum limits and aspect ratio preservation
    int max_width = 1200;   // Maximum window width
    int max_height = 800;   // Maximum window height
    
    gui_state->main_window_width = gui_state->original_image.width;
    gui_state->main_window_height = gui_state->original_image.height;
    
    // Scale down if image is too large
    if (gui_state->main_window_width > max_width || gui_state->main_window_height > max_height) {
        double scale_x = (double)max_width / gui_state->main_window_width;
        double scale_y = (double)max_height / gui_state->main_window_height;
        double scale = (scale_x < scale_y) ? scale_x : scale_y; // Use smaller scale to fit both dimensions
        
        gui_state->main_window_width = (int)(gui_state->main_window_width * scale);
        gui_state->main_window_height = (int)(gui_state->main_window_height * scale);
    }
    
    // Create main window
    gui_state->main_window = SDL_CreateWindow(
        "Image Viewer",
        gui_state->main_window_width, gui_state->main_window_height,
        SDL_WINDOW_RESIZABLE
    );
    
    // Bring main window to front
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
    
    // Create histogram window
    gui_state->histogram_window = SDL_CreateWindow(
        "Histogram & Controls",
        HISTOGRAM_WINDOW_WIDTH, HISTOGRAM_WINDOW_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );
    
    // Bring histogram window to front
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
    
    // Create renderers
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
    
    // Center windows on screen
    SDL_DisplayID display_id = SDL_GetDisplayForWindow(gui_state->main_window);
    SDL_Rect display_bounds;
    SDL_GetDisplayBounds(display_id, &display_bounds);
    
    int main_x = (display_bounds.w - gui_state->main_window_width) / 2;
    int main_y = (display_bounds.h - gui_state->main_window_height) / 2;
    SDL_SetWindowPosition(gui_state->main_window, main_x, main_y);
    
    int hist_x = main_x + gui_state->main_window_width + 20;
    int hist_y = main_y;
    SDL_SetWindowPosition(gui_state->histogram_window, hist_x, hist_y);
    
    // Ensure main window is in front after positioning
    SDL_RaiseWindow(gui_state->main_window);
    
    // Calculate initial histogram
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
        // Handle events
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
        
        // Render windows
        gui_render_main_window(gui_state);
        gui_render_histogram_window(gui_state);
        
        // Small delay to prevent excessive CPU usage
        SDL_Delay(16); // ~60 FPS
    }
}

void gui_render_main_window(GUIState* gui_state) {
    if (!gui_state || !gui_state->main_renderer) {
        return;
    }
    
    // Clear screen
    SDL_SetRenderDrawColor(gui_state->main_renderer, 0, 0, 0, 255);
    SDL_RenderClear(gui_state->main_renderer);
    
    // Create texture from grayscale image
    SDL_Surface* surface = SDL_CreateSurface(gui_state->current_grayscale.width, 
                                           gui_state->current_grayscale.height, 
                                           SDL_PIXELFORMAT_RGB24);
    if (surface) {
        // Convert grayscale to RGB
        Uint8* pixels = (Uint8*)surface->pixels;
        for (int i = 0; i < gui_state->current_grayscale.width * gui_state->current_grayscale.height; i++) {
            Uint8 gray = gui_state->current_grayscale.pixels[i];
            pixels[i * 3] = gray;     // R
            pixels[i * 3 + 1] = gray; // G
            pixels[i * 3 + 2] = gray; // B
        }
        
        SDL_Texture* texture = SDL_CreateTextureFromSurface(gui_state->main_renderer, surface);
        if (texture) {
            // Calculate scaling to fit window while preserving aspect ratio
            double scale_x = (double)gui_state->main_window_width / gui_state->current_grayscale.width;
            double scale_y = (double)gui_state->main_window_height / gui_state->current_grayscale.height;
            double scale = (scale_x < scale_y) ? scale_x : scale_y; // Use smaller scale to fit both dimensions
            
            int scaled_width = (int)(gui_state->current_grayscale.width * scale);
            int scaled_height = (int)(gui_state->current_grayscale.height * scale);
            
            // Center the image in the window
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
    
    // Clear screen
    SDL_SetRenderDrawColor(gui_state->histogram_renderer, 240, 240, 240, 255);
    SDL_RenderClear(gui_state->histogram_renderer);
    
    // Draw histogram
    int hist_x = 50;
    int hist_y = 50;
    int hist_width = HISTOGRAM_WIDTH;
    int hist_height = HISTOGRAM_HEIGHT;
    
    // Find maximum histogram value for scaling
    int max_count = 0;
    for (int i = 0; i < 256; i++) {
        if (gui_state->histogram[i] > max_count) {
            max_count = gui_state->histogram[i];
        }
    }
    
    if (max_count > 0) {
        // Draw histogram bars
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
}

void gui_shutdown(GuiApp* app) {
    if (!app) return;
    if (app->ren_image) SDL_DestroyRenderer(app->ren_image);
    if (app->win_image) SDL_DestroyWindow(app->win_image);
    if (app->ren_panel) SDL_DestroyRenderer(app->ren_panel);
    if (app->win_panel) SDL_DestroyWindow(app->win_panel);
}

bool gui_frame(GuiApp* app) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            return false;
        }
        if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE) {
            // Se qualquer janela fechar, encerramos
            return false;
        }
        // Futuro: teclado, redimensionamento, etc.
    }

    // Limpa e apresenta janelas
    SDL_SetRenderDrawColor(app->ren_image, 20, 20, 20, 255);
    SDL_RenderClear(app->ren_image);
    SDL_RenderPresent(app->ren_image);

    SDL_SetRenderDrawColor(app->ren_panel, 30, 30, 30, 255);
    SDL_RenderClear(app->ren_panel);
    SDL_RenderPresent(app->ren_panel);

    return true;
}

SDL_Texture* gui_make_texture_from_surface(SDL_Renderer* ren, SDL_Surface* surf) {
    if (!ren || !surf) return NULL;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, surf);
    if (!tex) {
        fprintf(stderr, "Erro ao criar textura: %s\n", SDL_GetError());
    }
    return tex;
}

void gui_draw_texture_fit(SDL_Renderer* ren, SDL_Texture* tex,
                          int win_w, int win_h, int img_w, int img_h) {
    if (!ren || !tex) return;

    float ar_img = (float)img_w / (float)img_h;
    float ar_win = (float)win_w / (float)win_h;
    SDL_Rect dst;

    if (ar_img > ar_win) {
        dst.w = win_w;
        dst.h = (int)(win_w / ar_img);
        dst.x = 0;
        dst.y = (win_h - dst.h) / 2;
    } else {
        dst.h = win_h;
        dst.w = (int)(win_h * ar_img);
        dst.y = 0;
        dst.x = (win_w - dst.w) / 2;
    }

    SDL_RenderCopy(ren, tex, NULL, &dst);
}

void gui_draw_panel_background(SDL_Renderer* r, int w, int h) {
    if (!r) return;

    // Cabeçalho
    SDL_Rect header = {0, 0, w, 64};
    SDL_SetRenderDrawColor(r, 40, 40, 40, 255);
    SDL_RenderFillRect(r, &header);

    // Rodapé
    SDL_Rect footer = {0, h - 64, w, 64};
    SDL_SetRenderDrawColor(r, 40, 40, 40, 255);
    SDL_RenderFillRect(r, &footer);

    // Caixa central de histograma (placeholder)
    SDL_Rect hist = {16, 80, w - 32, h - 160};
    SDL_SetRenderDrawColor(r, 60, 60, 60, 255);
    SDL_RenderDrawRect(r, &hist);
}