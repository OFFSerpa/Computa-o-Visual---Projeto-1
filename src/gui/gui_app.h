#ifndef GUI_APP_H
#define GUI_APP_H

#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct {
    SDL_Window*   win_image;
    SDL_Renderer* ren_image;
    SDL_Window*   win_panel;
    SDL_Renderer* ren_panel;
    int img_win_w, img_win_h;
    int panel_w,   panel_h;
} GuiApp;

/**
 * Initialize the GUI system
 * @param gui_state Pointer to GUI state structure
 * @return true on success, false on failure
 */
bool gui_init(GUIState* gui_state);

/**
 * Load an image and set up the GUI windows
 * @param gui_state Pointer to GUI state structure
 * @param image_path Path to the image file
 * @return true on success, false on failure
 */
bool gui_load_image(GUIState* gui_state, const char* image_path);

/**
 * Main GUI event loop
 * @param gui_state Pointer to GUI state structure
 */
void gui_run(GUIState* gui_state);

/**
 * Render the main window with the current image
 * @param gui_state Pointer to GUI state structure
 */
void gui_render_main_window(GUIState* gui_state);

/**
 * Render the histogram window with histogram and button
 * @param gui_state Pointer to GUI state structure
 */
void gui_render_histogram_window(GUIState* gui_state);

/* ADICIONE ESTES PROTÓTIPOS */
SDL_Texture* gui_make_texture_from_surface(SDL_Renderer* ren, SDL_Surface* surf);
void gui_draw_texture_fit(SDL_Renderer* ren, SDL_Texture* tex,
                          int win_w, int win_h, int img_w, int img_h);
void gui_draw_panel_background(SDL_Renderer* r, int w, int h);

#endif