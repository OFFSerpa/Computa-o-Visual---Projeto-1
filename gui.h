#ifndef GUI_H
#define GUI_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdbool.h>
#include "image_loader.h"
#include "image_analysis.h"

// Dimensões da janela GUI
#define HISTOGRAM_WINDOW_WIDTH 400
#define HISTOGRAM_WINDOW_HEIGHT 500
#define BUTTON_WIDTH 150
#define BUTTON_HEIGHT 40
#define HISTOGRAM_WIDTH 300
#define HISTOGRAM_HEIGHT 200

// Estados do botão
typedef enum {
    BUTTON_STATE_NORMAL,
    BUTTON_STATE_HOVER,
    BUTTON_STATE_PRESSED
} ButtonState;

// Estrutura de estados da GUI
typedef struct {
    SDL_Window* main_window;
    SDL_Window* histogram_window;
    SDL_Renderer* main_renderer;
    SDL_Renderer* histogram_renderer;
    TTF_Font* font;
    
    // dados da imagem
    ImageData original_image;
    GrayscaleImage current_grayscale;
    GrayscaleImage original_grayscale;
    bool is_equalized;
    
    // dados do Histograma
    int histogram[256];
    double avg_intensity;
    double std_deviation;
    
    // estado do botão
    ButtonState button_state;
    bool button_pressed;
    
    // dimensões da janela
    int main_window_width;
    int main_window_height;
    
    // Estado da execução
    bool running;
} GUIState;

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

/**
 * Calculate histogram from grayscale image
 * @param grayscale_image Source grayscale image
 * @param histogram Output histogram array (256 elements)
 * @param avg_intensity Output average intensity
 * @param std_deviation Output standard deviation
 */
void gui_calculate_histogram(const GrayscaleImage* grayscale_image, 
                           int histogram[256], 
                           double* avg_intensity, 
                           double* std_deviation);

/**
 * Perform histogram equalization on the current image
 * @param gui_state Pointer to GUI state structure
 */
void gui_equalize_histogram(GUIState* gui_state);

/**
 * Revert image to original grayscale version
 * @param gui_state Pointer to GUI state structure
 */
void gui_revert_image(GUIState* gui_state);

/**
 * Save current image to output_image.png
 * @param gui_state Pointer to GUI state structure
 * @return true on success, false on failure
 */
bool gui_save_image(GUIState* gui_state);

/**
 * Handle mouse events in histogram window
 * @param gui_state Pointer to GUI state structure
 * @param event SDL event
 */
void gui_handle_mouse_event(GUIState* gui_state, const SDL_Event* event);

/**
 * Get brightness classification string
 * @param avg_intensity Average intensity value
 * @return String describing brightness level
 */
const char* gui_get_brightness_classification(double avg_intensity);

/**
 * Get contrast classification string
 * @param std_deviation Standard deviation value
 * @return String describing contrast level
 */
const char* gui_get_contrast_classification(double std_deviation);

/**
 * Cleanup GUI resources
 * @param gui_state Pointer to GUI state structure
 */
void gui_cleanup(GUIState* gui_state);

#endif // GUI_H
