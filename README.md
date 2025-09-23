# Computação Visual - Processamento de Imagens

Arthur de Pina Balduino Leitão - 10400677
Ana Clara Melo Senne           - 10389744
Davi de Carvalho Sampaio       - 10428169
Vinicius Serpa Pansan          - 10254346

## Quick Start

### Build and Run
```bash
# Instalar dependências (macOS)
make install-deps-macos

# Compilar o projeto
make

# Testar com sua própria imagem
./bin/image_loader_demo images/sua_imagem.png

# Executar testes integrados
make test
```

## Uso Básico
```bash
# Carregar e exibir interface gráfica com uma imagem
./bin/image_loader_demo caminho/para/imagem.jpg

# O programa abrirá duas janelas:
# - Janela principal: exibe a imagem
# - Janela de histograma: mostra análise e controles
```

# Parte 1: Sistema de Carregamento de Imagens

A funcionalidade de carregamento de imagens é implementada como um módulo separado (`image_loader.c` e `image_loader.h`) que fornece uma API limpa para carregar e gerenciar imagens em aplicações de visão computacional.

### Arquitetura do Sistema

**Separação de Responsabilidades**: O módulo é completamente independente do código principal, seguindo princípios de programação modular. Isso permite reutilização em diferentes contextos de visão computacional sem modificações.

**Gerenciamento de Estado Global**: O sistema mantém um estado global de inicialização (`g_initialized`) para garantir que SDL2 seja configurado apenas uma vez e prevenir múltiplas inicializações.

**Abstração de Complexidade**: A API esconde a complexidade do SDL2/SDL2_image, oferecendo uma interface simplificada para operações comuns de carregamento de imagem.

### Estruturas de Dados

```c
typedef struct {
    SDL_Surface* surface;    // Superfície SDL com dados de pixel
    int width;              // Largura em pixels
    int height;             // Altura em pixels  
    int channels;           // Canais de cor (1-4)
    char* filename;         // Nome do arquivo original
} ImageData;
```

**SDL_Surface**: Contém os dados brutos dos pixels, informações de formato (RGB, RGBA, etc.), e metadados sobre organização da memória (pitch, máscaras de bits).

**Gerenciamento de Memória**: Cada `ImageData` aloca memória dinamicamente para o filename e referencia uma SDL_Surface que deve ser liberada apropriadamente.

### Códigos de Erro Estruturados

```c
typedef enum {
    IMG_SUCCESS = 0,                    // Operação bem-sucedida
    IMG_ERROR_FILE_NOT_FOUND,          // Arquivo inexistente ou inacessível
    IMG_ERROR_INVALID_FORMAT,          // Formato não suportado ou corrupto
    IMG_ERROR_SDL_NOT_INITIALIZED,     // SDL não foi inicializado
    IMG_ERROR_MEMORY_ALLOCATION,       // Falha na alocação de memória
    IMG_ERROR_UNKNOWN                  // Erro não categorizado
} ImageLoadError;
```

### Formatos Suportados e Detecção

- **PNG**: Suporte completo via libpng, incluindo transparência e compressão
- **JPG/JPEG**: Usando libjpeg, com suporte a diferentes qualidades de compressão
- **BMP**: Formato nativo do Windows, múltiplas profundidades de bit
- **GIF**: Incluindo animações (apenas primeiro frame é carregado)
- **TIF/TIFF**: Formatos de alta qualidade, múltiplas camadas

**Detecção Automática**: SDL2_image analisa os magic bytes do arquivo para determinar o formato automaticamente, independente da extensão.

### Fluxo de Carregamento Detalhado

#### 1. Inicialização (`image_loader_init()`)
```c
// Inicializa SDL_VIDEO (necessário para superfícies)
SDL_Init(SDL_INIT_VIDEO)

// Carrega bibliotecas de formato específicas
IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG)
```

#### 2. Validação Pré-carregamento
- **Verificação de Parâmetros**: Ponteiros nulos, strings vazias
- **Teste de Existência**: `fopen()` em modo binário para verificar acessibilidade
- **Verificação de Inicialização**: Estado global do sistema

#### 3. Carregamento de Dados (`IMG_Load()`)
```c
SDL_Surface* surface = IMG_Load(filename);
```
**Processo Interno**:
- Leitura e análise do cabeçalho do arquivo
- Determinação do formato baseada em magic bytes
- Decodificação usando biblioteca apropriada (libpng, libjpeg, etc.)
- Criação de SDL_Surface com layout de pixel otimizado

#### 4. Extração de Metadados
```c
image_data->width = surface->w;
image_data->height = surface->h;
image_data->channels = surface->format->BytesPerPixel;
```

**Informações de Formato**:
- **BytesPerPixel**: Número de bytes por pixel (1-4)
- **Format**: Estrutura detalhada com máscaras RGB, ordem de bytes
- **Pitch**: Bytes por linha (pode incluir padding para alinhamento)

#### 5. Tratamento de Erros Específicos
```c
// Análise da mensagem de erro SDL para categorização
const char* error = IMG_GetError();
if (strstr(error, "Unsupported image format")) {
    return IMG_ERROR_INVALID_FORMAT;
}
```

### Gerenciamento de Memória

**Alocação**:
- SDL_Surface aloca internamente buffer de pixels
- Filename é copiado dinamicamente com `malloc()`
- Estrutura ImageData é gerenciada pelo usuário

**Liberação**:
```c
void free_image_data(ImageData* image_data) {
    SDL_FreeSurface(image_data->surface);  // Libera buffer de pixels
    free(image_data->filename);            // Libera string do filename
    // Zera todos os campos para prevenir uso após liberação
}
```

### Considerações de Performance

**Carregamento Lazy**: Imagens são carregadas apenas quando solicitadas, não em lote.

**Formato de Superfície**: SDL2 pode converter automaticamente para formato otimizado para a plataforma de destino.

**Validação Prévia**: Verificação de arquivo antes do carregamento evita tentativas custosas em arquivos inválidos.

### Integração com Visão Computacional

**Acesso a Pixels**: SDL_Surface fornece acesso direto ao buffer de pixels via `surface->pixels`

**Múltiplos Formatos de Pixel**: Suporte automático para:
- Escala de cinza (8-bit)
- RGB (24-bit)  
- RGBA (32-bit)
- Formatos indexed color

**Compatibilidade**: Dados podem ser facilmente convertidos para bibliotecas como OpenCV, PIL, ou processamento manual de pixels.

A API é projetada para ser simples, mas robusta - carregue uma imagem com uma única chamada de função, obtenha informações detalhadas de erro se algo der errado, e acesse facilmente todas as propriedades da imagem para processamento posterior.

# Parte 2: Análise e Conversão para Escala de Cinza

O sistema inclui um módulo completo de análise de imagens (`image_analysis.c` e `image_analysis.h`) que fornece detecção automática de tipo de cor, conversão para escala de cinza e análise estatística para aplicações de visão computacional.

### Detecção Automática de Tipo de Imagem

**Classificação por Canais**: O sistema classifica automaticamente imagens baseado no número de canais:
- **1 canal**: Escala de cinza nativa
- **3 canais**: RGB sem transparência
- **4 canais**: RGBA com canal alpha

**Detecção Inteligente de Escala de Cinza**: Mesmo imagens armazenadas como RGB podem ser detectadas como escala de cinza se todos os pixels possuem valores R=G=B. O algoritmo verifica pixel por pixel com tolerância de ±1 para artefatos de compressão:

```c
// Verificação com tolerância para artefatos de compressão
if (abs(r - g) > 1 || abs(g - b) > 1 || abs(r - b) > 1) {
    is_grayscale = false;
}
```

### Conversão para Escala de Cinza

**Fórmula de Luminância**: Para imagens coloridas, utiliza-se a fórmula padrão ITU-R BT.709 que pondera os canais RGB baseado na sensibilidade do olho humano:

```
Y = 0.2125 × R + 0.7154 × G + 0.0721 × B
```

**Justificativa Técnica**:
- **Verde (0.7154)**: Maior peso devido à alta sensibilidade do olho humano ao verde
- **Vermelho (0.2125)**: Peso médio, segunda maior sensibilidade
- **Azul (0.0721)**: Menor peso, menor sensibilidade ocular

**Processo de Conversão**:
1. **Análise Prévia**: Determina se conversão ou extração é necessária
2. **Acesso Seguro aos Pixels**: Utiliza `SDL_LockSurface()` para acesso thread-safe
3. **Cálculo de Luminância**: Aplica a fórmula com arredondamento para o inteiro mais próximo
4. **Alocação de Memória**: Cria buffer contíguo para dados em escala de cinza

### Estruturas de Dados Especializadas

```c
typedef struct {
    Uint8* pixels;          // Buffer linear de pixels (0-255)
    int width, height;      // Dimensões da imagem
    size_t data_size;       // Tamanho total em bytes
    char* source_filename;  // Arquivo fonte original
} GrayscaleImage;
```

**Organização de Memória**: Os pixels são armazenados em formato linear (row-major order) para otimização de cache e acesso sequencial eficiente.

### Análise Estatística

**Métricas Calculadas**:
- **Intensidade Média**: Média aritmética de todos os pixels, indica brilho geral
- **Intensidade Mínima/Máxima**: Range dinâmico da imagem
- **Contraste**: Diferença entre intensidade máxima e mínima

**Algoritmo de Cálculo**:
```c
// Cálculo em uma única passada para eficiência
for (size_t i = 0; i < total_pixels; i++) {
    Uint8 pixel = grayscale_image->pixels[i];
    sum += pixel;
    min_intensity = (pixel < min_intensity) ? pixel : min_intensity;
    max_intensity = (pixel > max_intensity) ? pixel : max_intensity;
}
avg_intensity = (double)sum / total_pixels;
```

### Persistência de Dados

**Salvamento em PNG**: As imagens em escala de cinza são salvas como PNG RGB onde R=G=B para cada pixel, garantindo compatibilidade universal:

```c
// Conversão para RGB para salvamento
row[x * 3] = gray_value;     // R
row[x * 3 + 1] = gray_value; // G  
row[x * 3 + 2] = gray_value; // B
```

**Geração Automática de Nomes**: Converte automaticamente nomes de arquivos:
- `images/flowers.jpg` → `grayscale_images/flowers_gray.png`
- Preserva o nome base e adiciona sufixo `_gray`

### Acesso e Manipulação de Pixels

**Acesso Seguro**: Funções `get_grayscale_pixel()` e `set_grayscale_pixel()` com verificação de limites automática:

```c
// Fórmula de acesso linear
pixel_index = y * width + x;
```

**Verificação de Limites**: Todas as operações verificam coordenadas válidas (0 ≤ x < width, 0 ≤ y < height) para prevenir acessos inválidos à memória.

### Otimizações de Performance

- **Acesso Linear**: Dados organizados sequencialmente para otimização de cache
- **Cálculo Único**: Estatísticas calculadas em uma única passada pelos dados
- **Gerenciamento Eficiente**: Funções dedicadas para alocação e liberação de memória
- **Conversão In-Place**: Quando possível, reutiliza estruturas existentes

O módulo serve como base sólida para operações avançadas de visão computacional, fornecendo dados em escala de cinza normalizados e estatísticas essenciais para algoritmos subsequentes.

# Parte 3: Interface Gráfica de Usuário (GUI) com Duas Janelas

O sistema implementa uma interface gráfica completa usando SDL3 e SDL3_ttf, fornecendo uma experiência interativa para análise e processamento de imagens. A arquitetura GUI é modular e extensível, separando claramente a lógica de apresentação da lógica de negócio.

### Arquitetura da Interface

**Separação de Responsabilidades**: A GUI é implementada em módulos separados (`gui.c` e `gui.h`) que encapsulam toda a lógica de interface, mantendo o código principal limpo e focado na funcionalidade core.

**Gerenciamento de Estado Centralizado**: Uma estrutura `GUIState` centraliza todo o estado da aplicação, incluindo janelas, renderizadores, dados de imagem e estado de interação.

```c
typedef struct {
    SDL_Window* main_window;           // Janela principal para exibição da imagem
    SDL_Window* histogram_window;      // Janela secundária para histograma e controles
    SDL_Renderer* main_renderer;       // Renderizador da janela principal
    SDL_Renderer* histogram_renderer;  // Renderizador da janela de histograma
    TTF_Font* font;                   // Fonte para renderização de texto
    
    // Dados de imagem
    ImageData original_image;          // Imagem original carregada
    GrayscaleImage current_grayscale;  // Versão atual em escala de cinza
    GrayscaleImage original_grayscale; // Backup da versão original
    
    // Estado da aplicação
    bool is_equalized;                // Flag de equalização ativa
    ButtonState button_state;         // Estado do botão de controle
    bool running;                     // Flag de execução da aplicação
} GUIState;
```

### Sistema de Fontes Cross-Platform

**Fonte Embutida**: O projeto inclui uma fonte DejaVu Sans (`fonts/DejaVuSans.ttf`) que vem incluída no repositório, garantindo renderização de texto consistente em todas as plataformas.

**Carregamento Hierárquico**: O sistema implementa uma estratégia de fallback para carregamento de fontes:

```c
// 1. Tenta carregar a fonte embutida primeiro
gui_state->font = TTF_OpenFont("fonts/DejaVuSans.ttf", 16);

// 2. Fallback para fontes do sistema se a embutida falhar
if (!gui_state->font) {
    gui_state->font = TTF_OpenFont("/System/Library/Fonts/Arial.ttf", 16);
    // ... outros fallbacks para Linux/Windows
}
```

**Vantagens**:
- **Consistência**: Mesma aparência de texto em todos os sistemas
- **Portabilidade**: Funciona sem dependências de fontes do sistema
- **Manutenibilidade**: Fonte controlada pelo projeto, não pelo ambiente

### Sistema de Janelas Duplas

**Janela Principal**: 
- **Adaptação Dinâmica**: O tamanho da janela se adapta automaticamente às dimensões da imagem carregada
- **Centralização Automática**: A janela é posicionada no centro da tela principal
- **Renderização Otimizada**: Utiliza SDL3_Renderer para renderização acelerada por hardware

**Janela de Histograma**:
- **Tamanho Fixo**: 400x500 pixels para consistência da interface
- **Posicionamento Relativo**: Posicionada ao lado da janela principal com offset de 20 pixels
- **Controles Integrados**: Contém histograma, estatísticas e botões de controle

### Inicialização e Configuração

**Inicialização Sequencial**:
```c
bool gui_init(GUIState* gui_state) {
    // 1. Inicialização do SDL3
    SDL_Init(SDL_INIT_VIDEO);
    
    // 2. Inicialização do SDL3_ttf para renderização de texto
    TTF_Init();
    
    // 3. Inicialização do sistema de carregamento de imagens
    image_loader_init();
    
    // 4. Configuração de fontes com fallback
    gui_state->font = TTF_OpenFont("/System/Library/Fonts/Arial.ttf", 16);
    // Fallbacks para diferentes sistemas operacionais
}
```

**Gerenciamento de Fontes**: O sistema tenta carregar fontes em múltiplos caminhos para compatibilidade cross-platform:
- macOS: `/System/Library/Fonts/Arial.ttf`, `/System/Library/Fonts/Helvetica.ttc`
- Linux: `/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf`
- Fallback para fontes locais

### Sistema de Renderização

**Renderização da Janela Principal**:
```c
void gui_render_main_window(GUIState* gui_state) {
    // 1. Limpeza da tela
    SDL_SetRenderDrawColor(gui_state->main_renderer, 0, 0, 0, 255);
    SDL_RenderClear(gui_state->main_renderer);
    
    // 2. Conversão de escala de cinza para RGB
    SDL_Surface* surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGB24);
    // Conversão pixel por pixel: R=G=B=gray_value
    
    // 3. Criação de textura e renderização
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
}
```

**Otimizações de Performance**:
- **Texturas SDL3**: Utilização de texturas para renderização acelerada
- **Conversão Eficiente**: Conversão de escala de cinza para RGB em uma única passada
- **Gerenciamento de Memória**: Liberação imediata de superfícies temporárias

### Sistema de Eventos

**Loop Principal de Eventos**:
```c
void gui_run(GUIState* gui_state) {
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
                case SDL_EVENT_MOUSE_MOTION:
                    gui_handle_mouse_event(gui_state, &event);
                    break;
            }
        }
        // Renderização das janelas
        gui_render_main_window(gui_state);
        gui_render_histogram_window(gui_state);
        SDL_Delay(16); // ~60 FPS
    }
}
```

**Tratamento de Eventos de Mouse**: Sistema sofisticado para detecção de hover e clique em botões com feedback visual em tempo real.

### Gerenciamento de Memória Avançado

**Alocação Segura**: Todas as alocações são verificadas e tratadas com fallback apropriado.

**Liberação Robusta**: Sistema de cleanup que previne vazamentos de memória e double-free:
```c
void gui_cleanup(GUIState* gui_state) {
    // Verificação de ponteiros válidos antes da liberação
    if (gui_state->current_grayscale.pixels) {
        free_grayscale_image(&gui_state->current_grayscale);
        memset(&gui_state->current_grayscale, 0, sizeof(GrayscaleImage));
    }
    // Limpeza sequencial de todos os recursos
}
```

# Parte 4: Análise e Exibição do Histograma

O sistema implementa análise estatística avançada de histogramas com classificação automática de brilho e contraste, fornecendo insights quantitativos sobre as características visuais da imagem.

### Cálculo do Histograma

**Algoritmo de Cálculo Eficiente**:
```c
void gui_calculate_histogram(const GrayscaleImage* grayscale_image, 
                           int histogram[256], 
                           double* avg_intensity, 
                           double* std_deviation) {
    // Inicialização do histograma
    memset(histogram, 0, 256 * sizeof(int));
    
    // Cálculo em uma única passada
    double sum = 0.0;
    int total_pixels = grayscale_image->width * grayscale_image->height;
    
    for (int i = 0; i < total_pixels; i++) {
        Uint8 pixel_value = grayscale_image->pixels[i];
        histogram[pixel_value]++;
        sum += pixel_value;
    }
    
    *avg_intensity = sum / total_pixels;
    
    // Cálculo do desvio padrão
    double variance_sum = 0.0;
    for (int i = 0; i < total_pixels; i++) {
        double diff = grayscale_image->pixels[i] - *avg_intensity;
        variance_sum += diff * diff;
    }
    *std_deviation = sqrt(variance_sum / total_pixels);
}
```

**Otimizações de Performance**:
- **Passada Única**: Histograma e estatísticas calculados simultaneamente
- **Acesso Linear**: Otimização de cache através de acesso sequencial aos pixels
- **Cálculo Matemático Eficiente**: Uso de operações de ponto flutuante apenas quando necessário

### Visualização do Histograma

**Renderização Gráfica**:
```c
// Encontrar valor máximo para normalização
int max_count = 0;
for (int i = 0; i < 256; i++) {
    if (gui_state->histogram[i] > max_count) {
        max_count = gui_state->histogram[i];
    }
}

// Renderização das barras do histograma
SDL_SetRenderDrawColor(renderer, 100, 150, 200, 255);
for (int i = 0; i < 256; i++) {
    int bar_height = (int)((double)histogram[i] / max_count * hist_height);
    SDL_FRect bar = {
        hist_x + i * hist_width / 256,
        hist_y + hist_height - bar_height,
        hist_width / 256,
        bar_height
    };
    SDL_RenderFillRect(renderer, &bar);
}
```

**Características Visuais**:
- **Normalização Automática**: Barras escaladas para ocupar toda a altura disponível
- **Cores Consistentes**: Esquema de cores azul para melhor contraste
- **Bordas Definidas**: Contorno preto para delimitação clara
- **Resolução de 256 Barras**: Uma barra para cada nível de intensidade (0-255)

### Classificação Automática de Brilho

**Algoritmo de Classificação**:
```c
const char* gui_get_brightness_classification(double avg_intensity) {
    if (avg_intensity < 85) {
        return "Dark";      // 0-84: Imagem escura
    } else if (avg_intensity < 170) {
        return "Medium";    // 85-169: Brilho médio
    } else {
        return "Bright";    // 170-255: Imagem clara
    }
}
```

**Justificativa Técnica**:
- **Limiar 85**: Corresponde a aproximadamente 1/3 da escala (255/3 ≈ 85)
- **Limiar 170**: Corresponde a aproximadamente 2/3 da escala (255*2/3 ≈ 170)
- **Classificação Baseada em Percepção**: Limiares alinhados com a percepção humana de brilho

### Classificação Automática de Contraste

**Algoritmo de Classificação**:
```c
const char* gui_get_contrast_classification(double std_deviation) {
    if (std_deviation < 30) {
        return "Low";       // Baixo contraste
    } else if (std_deviation < 60) {
        return "Medium";    // Contraste médio
    } else {
        return "High";      // Alto contraste
    }
}
```

**Interpretação Estatística**:
- **Desvio Padrão Baixo (< 30)**: Pouca variação entre pixels, imagem "plana"
- **Desvio Padrão Médio (30-60)**: Variação moderada, contraste equilibrado
- **Desvio Padrão Alto (> 60)**: Grande variação, imagem com alto contraste

### Renderização de Texto e Estatísticas

**Sistema de Texto com SDL3_ttf**:
```c
// Renderização de informações estatísticas
char info_text[256];
snprintf(info_text, sizeof(info_text), 
        "Avg Intensity: %.1f (%s)\nStd Dev: %.1f (%s)",
        gui_state->avg_intensity, 
        gui_get_brightness_classification(gui_state->avg_intensity),
        gui_state->std_deviation,
        gui_get_contrast_classification(gui_state->std_deviation));

SDL_Surface* text_surface = TTF_RenderText_Blended(font, info_text, 
                                                 strlen(info_text),
                                                 (SDL_Color){0, 0, 0, 255});
```

**Características do Texto**:
- **Formatação Dinâmica**: Valores numéricos com 1 casa decimal
- **Classificação Integrada**: Categorias de brilho e contraste exibidas automaticamente
- **Posicionamento Inteligente**: Texto posicionado abaixo do histograma para melhor legibilidade

### Atualização em Tempo Real

**Sistema de Refresh**: O histograma é recalculado e redesenhado sempre que:
- Uma nova imagem é carregada
- A equalização do histograma é aplicada ou revertida
- O usuário interage com os controles

**Eficiência de Renderização**: Apenas as áreas necessárias são redesenhadas, mantendo performance otimizada mesmo com imagens grandes.

# Parte 5: Equalização do Histograma

A equalização do histograma é uma técnica fundamental de processamento de imagens que redistribui os valores de intensidade para melhorar o contraste e a distribuição tonal da imagem.

### Fundamentos Teóricos

**Objetivo**: Transformar uma imagem com distribuição desigual de intensidades em uma imagem com distribuição uniforme, maximizando o contraste visual.

**Fórmula Matemática**:
```
s = T(r) = (L-1) * CDF(r) / (M*N)
```

Onde:
- `s`: Valor de saída equalizado
- `r`: Valor de entrada original
- `L`: Número de níveis de intensidade (256 para imagens de 8 bits)
- `CDF(r)`: Função de distribuição cumulativa
- `M*N`: Número total de pixels na imagem

### Implementação do Algoritmo

**Cálculo da Função de Distribuição Cumulativa (CDF)**:
```c
void gui_equalize_histogram(GUIState* gui_state) {
    // Calcular CDF
    int cdf[256];
    int total_pixels = gui_state->current_grayscale.width * 
                      gui_state->current_grayscale.height;
    
    cdf[0] = gui_state->histogram[0];
    for (int i = 1; i < 256; i++) {
        cdf[i] = cdf[i-1] + gui_state->histogram[i];
    }
    
    // Aplicar transformação
    for (int i = 0; i < total_pixels; i++) {
        Uint8 old_value = gui_state->current_grayscale.pixels[i];
        Uint8 new_value = (Uint8)((double)cdf[old_value] / total_pixels * 255);
        gui_state->current_grayscale.pixels[i] = new_value;
    }
}
```

**Características da Implementação**:
- **Cálculo In-Place**: Modifica diretamente o buffer de pixels atual
- **Preservação do Original**: Mantém backup da imagem original para reversão
- **Normalização Automática**: Escala o resultado para o range 0-255

### Sistema de Controle Interativo

**Estados do Botão**:
```c
typedef enum {
    BUTTON_STATE_NORMAL,    // Estado padrão (azul)
    BUTTON_STATE_HOVER,     // Mouse sobre o botão (azul claro)
    BUTTON_STATE_PRESSED    // Botão pressionado (azul escuro)
} ButtonState;
```

**Renderização Visual do Botão**:
```c
// Cores baseadas no estado
switch (gui_state->button_state) {
    case BUTTON_STATE_NORMAL:
        SDL_SetRenderDrawColor(renderer, 100, 150, 255, 255);
        break;
    case BUTTON_STATE_HOVER:
        SDL_SetRenderDrawColor(renderer, 150, 200, 255, 255);
        break;
    case BUTTON_STATE_PRESSED:
        SDL_SetRenderDrawColor(renderer, 50, 100, 200, 255);
        break;
}

// Renderização do botão
SDL_FRect button_rect = {button_x, button_y, BUTTON_WIDTH, BUTTON_HEIGHT};
SDL_RenderFillRect(renderer, &button_rect);
```

### Sistema de Toggle Inteligente

**Lógica de Alternância**:
```c
// Detecção de clique no botão
if (gui_state->button_pressed && mouse_over_button) {
    if (gui_state->is_equalized) {
        gui_revert_image(gui_state);      // Reverter para original
    } else {
        gui_equalize_histogram(gui_state); // Aplicar equalização
    }
}
```

**Texto Dinâmico do Botão**:
```c
const char* button_text = gui_state->is_equalized ? "Original" : "Equalize";
```

### Reversão para Imagem Original

**Algoritmo de Reversão**:
```c
void gui_revert_image(GUIState* gui_state) {
    if (!gui_state || !gui_state->is_equalized) {
        return;
    }
    
    // Restaurar pixels originais
    memcpy(gui_state->current_grayscale.pixels, 
           gui_state->original_grayscale.pixels, 
           gui_state->current_grayscale.data_size);
    
    gui_state->is_equalized = false;
    
    // Recalcular histograma
    gui_calculate_histogram(&gui_state->current_grayscale, 
                          gui_state->histogram, 
                          &gui_state->avg_intensity, 
                          &gui_state->std_deviation);
}
```

**Características da Reversão**:
- **Cópia Eficiente**: Utiliza `memcpy()` para restauração rápida
- **Atualização Automática**: Recalcula histograma e estatísticas
- **Estado Consistente**: Mantém sincronização entre dados e interface

### Tratamento de Eventos de Mouse

**Detecção de Interação**:
```c
void gui_handle_mouse_event(GUIState* gui_state, const SDL_Event* event) {
    // Verificar se mouse está sobre a janela de histograma
    SDL_WindowID window_id = SDL_GetWindowID(gui_state->histogram_window);
    if (event->button.windowID != window_id) {
        return;
    }
    
    // Calcular posição do botão
    int button_x = (HISTOGRAM_WINDOW_WIDTH - BUTTON_WIDTH) / 2;
    int button_y = 50 + HISTOGRAM_HEIGHT + 30;
    
    // Verificar se mouse está sobre o botão
    bool mouse_over_button = (mouse_x >= button_x && mouse_x <= button_x + BUTTON_WIDTH &&
                             mouse_y >= button_y && mouse_y <= button_y + BUTTON_HEIGHT);
    
    // Tratar diferentes tipos de eventos
    switch (event->type) {
        case SDL_EVENT_MOUSE_MOTION:
            gui_state->button_state = mouse_over_button ? 
                BUTTON_STATE_HOVER : BUTTON_STATE_NORMAL;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (mouse_over_button && event->button.button == SDL_BUTTON_LEFT) {
                gui_state->button_state = BUTTON_STATE_PRESSED;
                gui_state->button_pressed = true;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (gui_state->button_pressed && mouse_over_button) {
                // Executar ação de toggle
            }
            break;
    }
}
```

### Atualização em Tempo Real

**Sistema de Refresh Automático**: Após qualquer modificação na imagem:
1. **Recálculo do Histograma**: Nova distribuição de intensidades
2. **Atualização de Estatísticas**: Novos valores de média e desvio padrão
3. **Redesenho da Interface**: Histograma e texto atualizados
4. **Renderização da Imagem**: Janela principal atualizada

**Performance Otimizada**: Apenas as áreas modificadas são redesenhadas, mantendo responsividade mesmo com imagens grandes.

# Parte 6: Salvar Imagem

O sistema implementa funcionalidade de salvamento de imagens com suporte a diferentes formatos e gerenciamento inteligente de arquivos, permitindo que o usuário preserve o resultado do processamento.

### Funcionalidade de Salvamento por Teclado

**Ativação por Tecla 'S'**:
```c
case SDL_EVENT_KEY_DOWN:
    if (event.key.key == SDLK_S) {
        gui_save_image(gui_state);
    }
    break;
```

**Características da Implementação**:
- **Ativação Global**: Funciona independente da janela em foco
- **Feedback Visual**: Mensagem de confirmação no console
- **Não-Bloqueante**: Operação assíncrona que não interrompe a interface

### Algoritmo de Salvamento

**Função Principal**:
```c
bool gui_save_image(GUIState* gui_state) {
    if (!gui_state) {
        return false;
    }
    
    return save_grayscale_image(&gui_state->current_grayscale, "output_image.png");
}
```

**Integração com Sistema Existente**: Reutiliza a função `save_grayscale_image()` do módulo de análise, garantindo consistência e reutilização de código.

### Processo de Salvamento Detalhado

**Conversão para Formato PNG**:
```c
bool save_grayscale_image(const GrayscaleImage* grayscale_image, const char* output_path) {
    // Criar superfície SDL para salvamento
    SDL_Surface* surface = SDL_CreateSurface(grayscale_image->width, 
                                           grayscale_image->height, 
                                           SDL_PIXELFORMAT_RGB24);
    
    // Converter escala de cinza para RGB
    Uint8* pixels = (Uint8*)surface->pixels;
    for (int i = 0; i < grayscale_image->width * grayscale_image->height; i++) {
        Uint8 gray = grayscale_image->pixels[i];
        pixels[i * 3] = gray;     // R
        pixels[i * 3 + 1] = gray; // G
        pixels[i * 3 + 2] = gray; // B
    }
    
    // Salvar como PNG
    bool result = IMG_SavePNG(surface, output_path);
    SDL_DestroySurface(surface);
    return result;
}
```

**Características Técnicas**:
- **Formato PNG**: Escolhido por sua compressão sem perdas e suporte universal
- **Conversão RGB**: Cada pixel em escala de cinza é convertido para R=G=B
- **Gerenciamento de Memória**: Superfície temporária é criada e destruída automaticamente

### Gerenciamento de Arquivos

**Nome de Arquivo Fixo**: `output_image.png`
- **Simplicidade**: Nome consistente e previsível
- **Sobrescrita Automática**: Arquivo existente é substituído sem confirmação
- **Localização**: Salvo no diretório de trabalho atual

**Tratamento de Erros**:
```c
if (!IMG_SavePNG(surface, output_path)) {
    fprintf(stderr, "Erro ao salvar imagem: %s\n", IMG_GetError());
    return false;
}
```

### Estados de Salvamento

**Salvamento do Estado Atual**: A função salva sempre a versão atual da imagem, que pode ser:
- **Imagem Original**: Se nenhuma equalização foi aplicada
- **Imagem Equalizada**: Se a equalização do histograma está ativa
- **Imagem Revertida**: Se a equalização foi aplicada e depois revertida

**Consistência de Dados**: O sistema garante que o arquivo salvo corresponde exatamente ao que está sendo exibido na janela principal.

### Integração com o Sistema de Eventos

**Captura de Teclado Global**:
```c
void gui_run(GUIState* gui_state) {
    SDL_Event event;
    while (gui_state->running) {
        while (SDL_PollEvent(&event)) {
            // Outros eventos...
            case SDL_EVENT_KEY_DOWN:
                if (event.key.key == SDLK_S) {
                    if (gui_save_image(gui_state)) {
                        printf("Imagem salva como: output_image.png\n");
                    } else {
                        printf("Erro ao salvar imagem\n");
                    }
                }
                break;
        }
        // Renderização contínua...
    }
}
```

**Feedback ao Usuário**: Mensagens de sucesso ou erro são exibidas no console para informar o resultado da operação.

### Considerações de Performance

**Operação Assíncrona**: O salvamento não bloqueia a interface gráfica, permitindo que o usuário continue interagindo durante o processo.

**Otimização de Memória**: A conversão é feita em uma única passada pelos pixels, minimizando o uso de memória temporária.

**Validação Prévia**: Verificações de parâmetros válidos antes de iniciar o processo de salvamento.

### Extensibilidade

**Arquitetura Modular**: A função de salvamento pode ser facilmente estendida para:
- **Múltiplos Formatos**: Adição de suporte a JPEG, BMP, etc.
- **Nomes Dinâmicos**: Implementação de diálogos para escolha de nome/arquivo
- **Compressão Configurável**: Parâmetros de qualidade para formatos com perdas
- **Metadados**: Inclusão de informações sobre processamento aplicado

O sistema de salvamento fornece uma funcionalidade essencial para preservar o trabalho do usuário, integrando-se perfeitamente com o fluxo de trabalho da aplicação de processamento de imagens.