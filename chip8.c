#include <stdio.h> 
#include <string.h>
#include <stdint.h>
#include <SDL2/SDL.h>

#define u8 uint8_t
#define u16 uint16_t
#define u32 uint32_t

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 320
#define PIXEL_WIDTH 10
#define RESOLUTION_WIDTH 64
#define RESOLUTION_HEIGHT 32

typedef enum {
    EMULATOR_QUIT,
    EMULATOR_RUNNING,
    EMULATOR_PAUSE
} emulator_status ;

typedef struct {
    SDL_Window* window ;
    SDL_Renderer* renderer ;
    SDL_Event event ;
} Screen ; 

typedef struct {
    uint8_t emulator_status ;
    uint8_t display_buffer[32][64] ;
} CHIP8 ;

//Initialize window, renderer and event
int init_screen(Screen *screen) {

    SDL_Window* window = SDL_CreateWindow("CHIP8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, 0) ;

    if(!window) {
        printf("Couldn't create window!") ;
        SDL_Quit() ;
        return 0 ;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, 
        -1, 
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!renderer) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 0;
    }

    screen->window = window ;
    screen->renderer = renderer ;

    return 1 ;
}

//Initialize the structure of the chip8 i.e., memory, flags, registers
void init_chip8(CHIP8* chip8) {
    chip8->emulator_status = EMULATOR_RUNNING ;
    memset(chip8->display_buffer, 0, sizeof(uint8_t)*64*32) ; 
}

// Initialize SDL2
int init_sdl()
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 0;
    }

    return 1 ;
}

// Cleanup
void destroy_screen(Screen *screen) {

    SDL_DestroyRenderer(screen->renderer) ;
    SDL_DestroyWindow(screen->window) ;
    SDL_Quit() ;
}

// Keyboard events and other events
void handle_events(Screen* screen, CHIP8* chip8) {

    while(SDL_PollEvent(&screen->event)) {
        if(screen->event.type == SDL_QUIT) {
            chip8->emulator_status = EMULATOR_QUIT ;
        }
    }

}

// clear screen 
void clear_screen(Screen* screen, int r, int g, int b, int a) {
    SDL_SetRenderDrawColor(screen->renderer, r, g, b, a) ;
    SDL_RenderClear(screen->renderer) ;
}

// draw from display buffer
void draw_screen(CHIP8* chip8, Screen* screen) {
    
    for(int row = 0; row < RESOLUTION_HEIGHT; row++) {
        for(int col = 0; col < RESOLUTION_WIDTH; col++) {
            if(chip8->display_buffer[row][col] == 1) {
                int x = col * PIXEL_WIDTH , y = row * PIXEL_WIDTH ;
    
                SDL_Rect rect = {x, y, PIXEL_WIDTH, PIXEL_WIDTH} ;
                SDL_SetRenderDrawColor(screen->renderer, 255, 255, 255, 255) ;
                SDL_RenderFillRect(screen->renderer, &rect) ;
            }
        }
    }
}

// ------------------------------------------------------------- main ------------------------------------------------------------

int main() {
    // Initialize SDL2
    if(init_sdl() == 0) return 0 ;

    // Initialize Screen
    Screen screen[1];
    if(init_screen(screen) == 0) return 0 ;

    // Initialize Chip8
    CHIP8 chip8[1] ;
    init_chip8(chip8) ;

    while(chip8->emulator_status == EMULATOR_RUNNING) {
        handle_events(screen, chip8) ;

        clear_screen(screen, 0, 0, 0, 255) ;
        draw_screen(chip8, screen) ;
        SDL_RenderPresent(screen->renderer) ;

    }

    // cleanup
    destroy_screen(screen) ;

    return 0 ;
}

// --------------------------------------------------------------***--------------------------------------------------------------
