#include <stdio.h> 
#include <string.h>
#include <stdint.h>
#include <SDL2/SDL.h>

/*
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
    .
    .
    .00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000

*/

#define u8 uint8_t
#define i8 int8_t
#define u16 uint16_t
#define i16 int16_t
#define u32 uint32_t

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 320
#define PIXEL_WIDTH 10
#define RESOLUTION_WIDTH 64
#define RESOLUTION_HEIGHT 32
#define FONTSET_SIZE 80

typedef enum {
    EMULATOR_QUIT,
    EMULATOR_RUNNING,
    EMULATOR_PAUSE
} emulator_status ;

const u8 fontset[FONTSET_SIZE] = {
	0xF0, 0x90, 0x90, 0x90, 0xF0,		// 0
	0x20, 0x60, 0x20, 0x20, 0x70,		// 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0,		// 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0,		// 3
	0x90, 0x90, 0xF0, 0x10, 0x10,		// 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0,		// 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0,		// 6
	0xF0, 0x10, 0x20, 0x40, 0x40,		// 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0,		// 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0,		// 9
	0xF0, 0x90, 0xF0, 0x90, 0x90,		// A
	0xE0, 0x90, 0xE0, 0x90, 0xE0,		// B
	0xF0, 0x80, 0x80, 0x80, 0xF0,		// C
	0xE0, 0x90, 0x90, 0x90, 0xE0,		// D
	0xF0, 0x80, 0xF0, 0x80, 0xF0,		// E
	0xF0, 0x80, 0xF0, 0x80, 0x80		// F
};

typedef enum {
    A = 10, B, C, D, E, F
} dec_value ;

typedef struct {
    u8 r, g, b, a ;
} Color ;

typedef struct {
    SDL_Window* window ;
    SDL_Renderer* renderer ;
    SDL_Event event ;

    Color fg_color ;
    Color bg_color ;

    u8 draw ;

} Screen ; 

typedef struct {
    u8 emulator_status ;
    u8 memory[4096] ;
    u16 stack[16] ;
    u8 SP ;
    u16 I ;
    u8 V[16] ;
    u16 PC ;
    u8 DT ;
    u8 ST ;

    u8 display_buffer[32][64] ;
    u8 keyboard[16] ;
    u8 key_press_awaited ;
    u8 key_in ;
} CHIP8 ;

// random 8-bit integer
u8 randU8() {
    return  rand() & 0xff ;
}

//Initialize window, renderer and event
int init_screen(Screen *screen, Color fgc, Color bgc) {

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

    screen->bg_color = bgc ;
    screen->fg_color = fgc ;

    screen->draw = 1 ; // set it to true at the beginning

    return 1 ;
}

//Initialize the structure of the chip8 i.e., memory, flags, registers
void init_chip8(CHIP8* chip8) {
    chip8->emulator_status = EMULATOR_RUNNING ;

    memset(chip8->display_buffer, 0, sizeof(u8) * 64 * 32) ;
    memset(chip8->stack, 0, 24 * sizeof(u16)) ;
    memset(chip8->V, 0, 16 * sizeof(u8)) ;
    memset(chip8->keyboard, 0, 16 * sizeof(u8)) ;
    chip8->SP = 0x00 ;
    chip8->I = 0x00 ;
    chip8->DT = 0x00 ;
    chip8->ST = 0x00 ;

    // load_fonts()
    memcpy(&chip8->memory[0x050], fontset, sizeof(fontset)) ;

    chip8->PC = 0x200 ;

    chip8->key_press_awaited = 0 ;
    chip8->key_in = -1 ;
}

// Load Program
int load_program(const char* filename, CHIP8* chip8) {
    FILE* file_ptr = fopen(filename, "rb") ;
    if(file_ptr == NULL){
        printf("Failed to read file! Filename : %s \n", filename) ;
    }

    size_t file_size = fread(&chip8->memory[0x200], 1, 4096 - 0x200, file_ptr) ;
    printf("%s loaded in Memory, Size : %dB \n", filename, file_size) ;

    fclose(file_ptr) ;
}

// Initialize SDL2
int init_sdl() {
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
    
        switch(screen->event.type) {
            case SDL_QUIT :
                chip8->emulator_status = EMULATOR_QUIT ;
                break ;

            case SDL_KEYDOWN :
                switch (screen->event.key.keysym.sym) {
                    case SDLK_1:
                        printf("1 pressed\n") ;
                        chip8->keyboard[1] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 1 ;
                        }
                        break ;

                    case SDLK_2:
                        chip8->keyboard[2] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 2 ;
                        }
                        break ;

                    case SDLK_3:
                        chip8->keyboard[3] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 3 ;
                        }
                        break ;
                    
                    case SDLK_4:
                        chip8->keyboard[C] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = C ;
                        }
                        break ;
                    
                    case SDLK_q:
                        chip8->keyboard[4] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 4 ;
                        }
                        break ;

                    case SDLK_w:
                        chip8->keyboard[5] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 5 ;
                        }
                        break ;

                    case SDLK_e:
                        chip8->keyboard[6] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 6 ;
                        }
                        break ;

                    case SDLK_r:
                        chip8->keyboard[D] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = D ;
                        }
                        break ;

                    case SDLK_a:
                        chip8->keyboard[7] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 7 ;
                        }
                        break ;

                    case SDLK_s:
                        chip8->keyboard[8] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 8 ;
                        }
                        break ;

                    case SDLK_d:
                        chip8->keyboard[9] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 9 ;
                        }
                        break ;

                    case SDLK_f:
                        chip8->keyboard[E] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = E ;
                        }
                        break ;

                    case SDLK_z:
                        chip8->keyboard[A] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = A ;
                        }
                        break ;

                    case SDLK_x:
                        chip8->keyboard[0] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = 0 ;
                        }
                        break ;

                    case SDLK_c:
                        chip8->keyboard[B] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = B ;
                        }
                        break ;

                    case SDLK_v:
                        chip8->keyboard[F] = 1 ; 
                        if(chip8->key_press_awaited) {
                            chip8->key_press_awaited = 0 ;
                            chip8->V[chip8->key_in] = F ;
                        }
                        break ;
                    
                    
                    default:break;
                }
                break ;
            case SDL_KEYUP :
                switch (screen->event.key.keysym.sym) {
                    case SDLK_1: printf("1 up\n") ; chip8->keyboard[1] = 0 ; break ;
                    case SDLK_2: chip8->keyboard[2] = 0 ; break ;
                    case SDLK_3: chip8->keyboard[3] = 0 ; break ;
                    case SDLK_4: chip8->keyboard[C] = 0 ; break ;
                    case SDLK_q: chip8->keyboard[4] = 0 ; break ;
                    case SDLK_w: chip8->keyboard[5] = 0 ; break ;
                    case SDLK_e: chip8->keyboard[6] = 0 ; break ;
                    case SDLK_r: chip8->keyboard[D] = 0 ; break ;
                    case SDLK_a: chip8->keyboard[7] = 0 ; break ;
                    case SDLK_s: chip8->keyboard[8] = 0 ; break ;
                    case SDLK_d: chip8->keyboard[9] = 0 ; break ;
                    case SDLK_f: chip8->keyboard[E] = 0 ; break ;
                    case SDLK_z: chip8->keyboard[A] = 0 ; break ;
                    case SDLK_x: chip8->keyboard[0] = 0 ; break ;
                    case SDLK_c: chip8->keyboard[B] = 0 ; break ;
                    case SDLK_v: chip8->keyboard[F] = 0 ; break ;
                    default:break;
                }
                break ;
            default : break ;
        }
    }

}

// clear screen 
void clear_screen(Screen* screen){
    SDL_SetRenderDrawColor(screen->renderer, screen->bg_color.r, screen->bg_color.g, screen->bg_color.b, screen->bg_color.a) ;
    SDL_RenderClear(screen->renderer) ;
}

// draw from display buffer
void draw_screen(CHIP8* chip8, Screen* screen) {
    
    for(int row = 0; row < RESOLUTION_HEIGHT; row++) {
        for(int col = 0; col < RESOLUTION_WIDTH; col++) {
            if(chip8->display_buffer[row][col] == 1) {
                int y = row * PIXEL_WIDTH ;
                int x = col * PIXEL_WIDTH ;
    
                SDL_Rect rect = {x, y, PIXEL_WIDTH, PIXEL_WIDTH} ;
                SDL_SetRenderDrawColor(screen->renderer, screen->fg_color.r, screen->fg_color.g, screen->fg_color.b, screen->fg_color.a) ;
                SDL_RenderFillRect(screen->renderer, &rect) ;
            }
        }
    }
}


void instruction_cycle(CHIP8* chip8, Screen* screen) {

    // Fetch
    u16 opcode = (chip8->memory[chip8->PC] << 8) | (chip8->memory[chip8->PC + 1]) ;
    chip8->PC += 2 ;

    u16 nnn = opcode & 0xfff ;
    u16 nn = opcode & 0xff ;
    u16 n = opcode & 0x0f ;

    u16 x = (opcode & 0x0f00) >> 8 ;
    u16 y = (opcode & 0x00f0) >> 4 ;
    

    // decode and execute
    switch(opcode >> 12) {

        case 0x00 :
            if(nnn == 0xe0) {
                memset(chip8->display_buffer, 0, sizeof(u8) * 64 * 32) ;
            }
            else if(nnn == 0x0ee) {
                chip8->PC = chip8->stack[--chip8->SP] ; 
            }
            
            break ;

        case 0x01 :
            chip8->PC = nnn ;

            break ;
        
        case 0x02 :
            chip8->stack[chip8->SP++] = chip8->PC ;
            chip8->PC = nnn ;

            break ;

        case 0x03 :
            if(chip8->V[x] == nn) {
                chip8->PC += 2 ;
            }
            break ;

        case 0x04 :
            if(chip8->V[x] != nn) {
                chip8->PC += 2 ;
            }
            break ;

        case 0x05 :
            if(chip8->V[x] == chip8->V[y]) {
                chip8->PC += 2 ;
            }
            break ;

        case 0x06 :
            chip8->V[x] = nn ;

            break ;

        case 0x07 :
            chip8->V[x] += nn ;
            break ;

        case 0x08 :
            switch(n) {
                case 0x0 :
                    chip8->V[x] = chip8->V[y] ;
                    break ;
                
                case 0x1 :
                    chip8->V[x] |= chip8->V[y] ;
                    break ;
                
                case 0x2 :
                    chip8->V[x] &= chip8->V[y] ;
                    break ;

                case 0x3 :
                    chip8->V[x] ^= chip8->V[y] ;
                    break ;

                case 0x4 :
                    u16 sum = chip8->V[x] + chip8->V[y] ;
                    chip8->V[F] = (sum > 0xff) ;
                    chip8->V[x] = sum & 0xff ;

                    break ;

                case 0x5 :
                    chip8->V[F] = (chip8->V[x] >= chip8->V[y]) ; 
                    chip8->V[x] -= chip8->V[y] ;

                    break ;

                case 0x6 :
                    chip8->V[F] = chip8->V[x] & 0x01 ;
                    chip8->V[x] >>= 1 ;

                    break ;

                case 0x7 :
                    chip8->V[F] = (chip8->V[y] >= chip8->V[x]) ; 
                    chip8->V[x] = chip8->V[y] - chip8->V[x] ;

                    break ;
                
                case 0xe :
                    chip8->V[F] = chip8->V[x] >> 7 ;
                    chip8->V[x] <<= 1 ;

                    break ;

                default :
                    printf("Unimplemented Instruction, Opcode : %x\n", opcode) ;
                    break ;

            }

            break ;

        case 0x09 :
            if(chip8->V[x] != chip8->V[y]) {
                chip8->PC += 2 ;
            }
            break ;

        case 0x0a :
            chip8->I = nnn ;
            break ;

        case 0x0b :
            chip8->PC = nnn + chip8->V[0] ;
            break ;

        case 0x0c :
            chip8->V[x] = randU8() & nn ;
            break ;

        case 0x0d :
            chip8->V[F] = 0 ;
            for(int i=0; i<n; i++) {
                u8 sprite = chip8->memory[chip8->I + i] ;

                int row = (chip8->V[y] + i) % RESOLUTION_HEIGHT ;
                
                for(int j=0; j<8; j++){
                    int col = (chip8->V[x] + j) % RESOLUTION_WIDTH ;
                    if(sprite & (0x80 >> j)) {
                        chip8->display_buffer[chip8->V[y] + i][chip8->V[x] + j] ^= 1 ;
                        if(chip8->display_buffer[chip8->V[y] + i][chip8->V[x] + j] == 0) {
                            chip8->V[F] = 1 ;
                        }
                    }
                }
            }
            screen->draw = 1 ;
            break ;

        case 0x0e :
            if(nn = 0x9e) {
                if(chip8->keyboard[chip8->V[x] & 0x0f] == 1) {
                    chip8->PC += 2 ;
                }
            }
            else if(nn == 0xa1) {
                if(chip8->keyboard[chip8->V[x] & 0x0f] != 1) {
                    chip8->PC += 2 ;
                }  
            }

            break ;

        case 0x0f :
            
            switch(nn) {
                case 0x07 :
                    chip8->V[x] = chip8->DT ;
                    break ;

                case 0x0a :
                    chip8->key_press_awaited = 1 ; 
                    chip8->key_in = x ;
                    break ;

                case 0x15 :
                    chip8->DT = chip8->V[x] ;
                    break ;

                case 0x18 :
                    chip8->ST = chip8->V[x] ;
                    break ;

                case 0x1e :
                    chip8->I += chip8->V[x] ;
                    break ;

                case 0x29 :
                    chip8->I = 0x50 + (5 * chip8->V[x]) ;
                    break ; 

                case 0x33 :
                    chip8->memory[chip8->I] = chip8->V[x] / 100 ;
                    chip8->memory[chip8->I + 1] = (chip8->V[x] / 10) % 10 ;
                    chip8->memory[chip8->I] = chip8->V[x] % 10 ;

                    break ;

                case 0x55 :
                    for(u8 i = 0; i <= x; i++) {
                        chip8->memory[chip8->I + i] = chip8->V[i] ;
                    }
                    break ;

                case 0x65 :
                    for(u8 i = 0; i <= x; i++) {
                        chip8->V[i] = chip8->memory[chip8->I + i] ;
                    }
                    break ;

                default :
                    printf("Unimplemented Instruction, Opcode : %x\n", opcode) ;
                    break ;
            }
            break ;

        default : 
            printf("Unimplemented Instruction, Opcode : %x\n", opcode) ;
            break ;

    }

    if(chip8->DT > 0) chip8->DT-- ;
    if(chip8->ST > 0) chip8->ST-- ;
    
}

// ------------------------------------------------------------- main ------------------------------------------------------------

int main(int argc, char* argv[]) {

    char* rom = NULL ;
    if(argc < 2) {
        rom = "IBM.ch8" ;
    }
    else {
        rom = argv[1] ;
    }
    Color fgc = (Color){
        .r = 255,
        .b = 255,
        .g = 255,
        .a = 255
    } ;

    Color bgc = (Color){
        .r = 0,
        .g = 0,
        .b = 0,
        .a = 255
    } ;
    // Initialize SDL2
    if(init_sdl() == 0) return 0 ;

    // Initialize Screen
    Screen screen[1];
    if(init_screen(screen,fgc, bgc) == 0) return 0 ;

    // Initialize Chip8
    CHIP8 chip8[1] ;
    init_chip8(chip8) ;

    // Load file
    load_program(rom, chip8) ;

    while(chip8->emulator_status == EMULATOR_RUNNING) {
        handle_events(screen, chip8) ;
        if(!chip8->key_press_awaited) {
            instruction_cycle(chip8, screen) ;
        }

        
        clear_screen(screen) ;
        draw_screen(chip8, screen) ;
        // screen->draw = 0 ;
        SDL_RenderPresent(screen->renderer) ;

        // SDL_Delay(16.66667) ;
    }
    // instruction_cycle(chip8, screen) ;

    // cleanup
    destroy_screen(screen) ;

    return 0 ;
}

// --------------------------------------------------------------***--------------------------------------------------------------
