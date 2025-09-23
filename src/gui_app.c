#include "gui_app.h"
#include <stdio.h>

bool gui_init(GUIState* gui_state) {
    if (!gui_state) {
        return false;
    }
    
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL could not initialize! SDL Error: %s\n", SDL_GetError());
        return false;
    }
    
    if (!TTF_Init()) {
        fprintf(stderr, "SDL_ttf could not initialize! SDL_ttf Error: %s\n", SDL_GetError());
        SDL_Quit();
        return false;
    }
    
    if (!image_loader_init()) {
        fprintf(stderr, "Failed to initialize image loader\n");
        TTF_Quit();
        SDL_Quit();
        return false;
    }
    
    memset(gui_state, 0, sizeof(GUIState));
    gui_state->running = true;
    gui_state->is_equalized = false;
    gui_state->button_state = BUTTON_STATE_NORMAL;
    
    gui_state->font = TTF_OpenFont("fonts/DejaVuSans.ttf", 16);
    if (!gui_state->font) {
        printf("Failed to load bundled font! Trying system fonts...\n");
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
    
    ImageLoadError result = load_image(image_path, &gui_state->original_image);
    if (result != IMG_SUCCESS) {
        fprintf(stderr, "Failed to load image: %s\n", get_image_error_string(result));
        return false;
    }
    
    if (!get_grayscale_image(&gui_state->original_image, &gui_state->original_grayscale)) {
        fprintf(stderr, "Failed to convert image to grayscale\n");
        free_image_data(&gui_state->original_image);
        return false;
    }
    
    gui_state->current_grayscale.width = gui_state->original_grayscale.width;
    gui_state->current_grayscale.height = gui_state->original_grayscale.height;
    gui_state->current_grayscale.data_size = gui_state->original_grayscale.data_size;
    gui_state->current_grayscale.source_filename = NULL;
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
    
    if (gui_state->main_window_width > max_width || gui_state->main_window_height > max_height) {
        double scale_x = (double)max_width / gui_state->main_window_width;
        double scale_y = (double)max_height / gui_state->main_window_height;
        double scale = (scale_x < scale_y) ? scale_x : scale_y; 
        
        gui_state->main_window_width = (int)(gui_state->main_window_width * scale);
        gui_state->main_window_height = (int)(gui_state->main_window_height * scale);
    }
    
    gui_state->main_window = SDL_CreateWindow(
        "Image Viewer",
        gui_state->main_window_width, gui_state->main_window_height,
        SDL_WINDOW_RESIZABLE
    );
    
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
    
    gui_state->histogram_window = SDL_CreateWindow(
        "Histogram & Controls",
        HISTOGRAM_WINDOW_WIDTH, HISTOGRAM_WINDOW_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );
    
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
    
    SDL_DisplayID display_id = SDL_GetDisplayForWindow(gui_state->main_window);
    SDL_Rect display_bounds;
    SDL_GetDisplayBounds(display_id, &display_bounds);
    
    int main_x = (display_bounds.w - gui_state->main_window_width) / 2;
    int main_y = (display_bounds.h - gui_state->main_window_height) / 2;
    SDL_SetWindowPosition(gui_state->main_window, main_x, main_y);
    
    int hist_x = main_x + gui_state->main_window_width + 20;
    int hist_y = main_y;
    SDL_SetWindowPosition(gui_state->histogram_window, hist_x, hist_y);
    
    SDL_RaiseWindow(gui_state->main_window);
    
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
        
        gui_render_main_window(gui_state);
        gui_render_histogram_window(gui_state);
        SDL_Delay(16);
    }
}

void gui_render_main_window(GUIState* gui_state) {
    if (!gui_state || !gui_state->main_renderer) {
        return;
    }
    
    SDL_SetRenderDrawColor(gui_state->main_renderer, 0, 0, 0, 255);
    SDL_RenderClear(gui_state->main_renderer);
    
    SDL_Surface* surface = SDL_CreateSurface(gui_state->current_grayscale.width, 
                                           gui_state->current_grayscale.height, 
                                           SDL_PIXELFORMAT_RGB24);
    if (surface) {
        Uint8* pixels = (Uint8*)surface->pixels;
        for (int i = 0; i < gui_state->current_grayscale.width * gui_state->current_grayscale.height; i++) {
            Uint8 gray = gui_state->current_grayscale.pixels[i];
            pixels[i * 3] = gray;     
            pixels[i * 3 + 1] = gray; 
            pixels[i * 3 + 2] = gray;
        }
        
        SDL_Texture* texture = SDL_CreateTextureFromSurface(gui_state->main_renderer, surface);
        if (texture) {
            double scale_x = (double)gui_state->main_window_width / gui_state->current_grayscale.width;
            double scale_y = (double)gui_state->main_window_height / gui_state->current_grayscale.height;
            double scale = (scale_x < scale_y) ? scale_x : scale_y;
            
            int scaled_width = (int)(gui_state->current_grayscale.width * scale);
            int scaled_height = (int)(gui_state->current_grayscale.height * scale);
            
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
    
    SDL_SetRenderDrawColor(gui_state->histogram_renderer, 240, 240, 240, 255);
    SDL_RenderClear(gui_state->histogram_renderer);
    
    int hist_x = 50;
    int hist_y = 50;
    int hist_width = HISTOGRAM_WIDTH;
    int hist_height = HISTOGRAM_HEIGHT;
    
    int max_count = 0;
    for (int i = 0; i < 256; i++) {
        if (gui_state->histogram[i] > max_count) {
            max_count = gui_state->histogram[i];
        }
    }
    
    if (max_count > 0) {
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
    
    memset(histogram, 0, 256 * sizeof(int));
    
    double sum = 0.0;
    int total_pixels = grayscale_image->width * grayscale_image->height;
    
    for (int i = 0; i < total_pixels; i++) {
        Uint8 pixel_value = grayscale_image->pixels[i];
        histogram[pixel_value]++;
        sum += pixel_value;
    }
    
    *avg_intensity = sum / total_pixels;
    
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
    
    int cdf[256];
    int total_pixels = gui_state->current_grayscale.width * gui_state->current_grayscale.height;
    
    cdf[0] = gui_state->histogram[0];
    for (int i = 1; i < 256; i++) {
        cdf[i] = cdf[i-1] + gui_state->histogram[i];
    }
    
    for (int i = 0; i < total_pixels; i++) {
        Uint8 old_value = gui_state->current_grayscale.pixels[i];
        Uint8 new_value = (Uint8)((double)cdf[old_value] / total_pixels * 255);
        gui_state->current_grayscale.pixels[i] = new_value;
    }
    
    gui_state->is_equalized = true;
    
    gui_calculate_histogram(&gui_state->current_grayscale, 
                          gui_state->histogram, 
                          &gui_state->avg_intensity, 
                          &gui_state->std_deviation);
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
    if (gui_state->current_grayscale.pixels) {
        free_grayscale_image(&gui_state->current_grayscale);
        memset(&gui_state->current_grayscale, 0, sizeof(GrayscaleImage));
    }
    if (gui_state->original_grayscale.pixels) {
        free_grayscale_image(&gui_state->original_grayscale);
        memset(&gui_state->original_grayscale, 0, sizeof(GrayscaleImage));
    }
    
    if (gui_state->original_image.surface) {
        free_image_data(&gui_state->original_image);
        memset(&gui_state->original_image, 0, sizeof(ImageData));
    }
    
    if (gui_state->main_renderer) {
        SDL_DestroyRenderer(gui_state->main_renderer);
        gui_state->main_renderer = NULL;
    }
    if (gui_state->histogram_renderer) {
        SDL_DestroyRenderer(gui_state->histogram_renderer);
        gui_state->histogram_renderer = NULL;
    }
    
    if (gui_state->main_window) {
        SDL_DestroyWindow(gui_state->main_window);
        gui_state->main_window = NULL;
    }
    if (gui_state->histogram_window) {
        SDL_DestroyWindow(gui_state->histogram_window);
        gui_state->histogram_window = NULL;
    }
    
    if (gui_state->font) {
        TTF_CloseFont(gui_state->font);
        gui_state->font = NULL;
    }
    
    image_loader_cleanup();
    TTF_Quit();
    SDL_Quit();
}
