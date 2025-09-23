#include "image_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Flag global para rastrear o status de inicialização
static bool g_initialized = false;

bool image_loader_init(void) {
    if (g_initialized) {
        return true;
    }
    
    // Inicializa o SDL se ainda não tiver feito isso
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "Nao foi possivel inicializar o SDL: %s\n", SDL_GetError());
        return false;
    }
    
    // SDL3_image não requer inicialização explícita
    // É inicializado automaticamente quando o SDL é inicializado
    
    g_initialized = true;
    printf("Loader de imagem iniciado com sucesso\n");
    return true;
}

ImageLoadError load_image(const char* filename, ImageData* image_data) {
    if (!g_initialized) {
        fprintf(stderr, "Loader de imagem nao inicializado.\n");
        return IMG_ERROR_SDL_NOT_INITIALIZED;
    }
    
    if (!filename || !image_data) {
        fprintf(stderr, "Parametros invalidos para carregar imagem\n");
        return IMG_ERROR_UNKNOWN;
    }
    
    // Inicializa a estrutura image_data
    memset(image_data, 0, sizeof(ImageData));
    
    // Verifica se o arquivo existe
    if (!file_exists(filename)) {
        fprintf(stderr, "Arquivo nao encontrado: %s\n", filename);
        return IMG_ERROR_FILE_NOT_FOUND;
    }
    
    // Carrega a imagem
    SDL_Surface* loaded_surface = IMG_Load(filename);
    if (!loaded_surface) {
        fprintf(stderr, "Nao foi possivel inicializar imagem %s! SDL Error: %s\n", 
                filename, SDL_GetError());
        
        // Tenta determinar o tipo de erro específico
        const char* error = SDL_GetError();
        if (strstr(error, "Formato nao validado") || 
            strstr(error, "not a") || 
            strstr(error, "Invalid")) {
            return IMG_ERROR_INVALID_FORMAT;
        }
        return IMG_ERROR_UNKNOWN;
    }
    
    // Guarda a informação da imagem
    image_data->surface = loaded_surface;
    image_data->width = loaded_surface->w;
    image_data->height = loaded_surface->h;
    
    // Obtém bytes por pixel a partir de detalhes de formato
    const SDL_PixelFormatDetails* format_details = SDL_GetPixelFormatDetails(loaded_surface->format);
    image_data->channels = format_details ? format_details->bytes_per_pixel : 0;
    
    // Armazena nome do arquivo (faz uma cópia)
    size_t filename_len = strlen(filename) + 1;
    image_data->filename = malloc(filename_len);
    if (image_data->filename) {
        strncpy(image_data->filename, filename, filename_len);
    }
    
    printf("Imagem carregada com sucesso: %s (%dx%d, %d channels)\n", 
           filename, image_data->width, image_data->height, image_data->channels);
    
    return IMG_SUCCESS;
}

void free_image_data(ImageData* image_data) {
    if (!image_data) {
        return;
    }
    
    if (image_data->surface) {
        SDL_DestroySurface(image_data->surface);
        image_data->surface = NULL;
    }
    
    if (image_data->filename) {
        free(image_data->filename);
        image_data->filename = NULL;
    }
    
    // Reinicia outros campos
    image_data->width = 0;
    image_data->height = 0;
    image_data->channels = 0;
}

const char* get_image_error_string(ImageLoadError error) {
    switch (error) {
        case IMG_SUCCESS:
            return "Succeso";
        case IMG_ERROR_FILE_NOT_FOUND:
            return "Arquivo não encontrado";
        case IMG_ERROR_INVALID_FORMAT:
            return "Imagem em formato inválido ou não suportado";
        case IMG_ERROR_SDL_NOT_INITIALIZED:
            return "SDL não inicializado";
        case IMG_ERROR_MEMORY_ALLOCATION:
            return "Falha na alocação de memória";
        case IMG_ERROR_UNKNOWN:
        default:
            return "Erro desconhecido";
    }
}

bool file_exists(const char* filename) {
    if (!filename) {
        return false;
    }
    
    FILE* file = fopen(filename, "rb");
    if (file) {
        fclose(file);
        return true;
    }
    return false;
}

const char* get_supported_formats(void) {
    return "Formatos suportados: PNG, JPG, JPEG, BMP, GIF, TIF, TIFF";
}

void image_loader_cleanup(void) {
    if (!g_initialized) {
        return;
    }
    
    // SDL3_image não requer limpeza explícita
    SDL_Quit();
    g_initialized = false;
    printf("Loader de imagem limpo\n");
}
