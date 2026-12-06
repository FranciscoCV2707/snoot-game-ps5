/* Prueba mínima de SDL2 para PS5 (T-881): ventana, un rectángulo y el mando. */
#include <SDL.h>

int
main(int argc, char *argv[])
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Rect rect;
    int count;
    int i;
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) != 0) {
        return 1;
    }
    window = SDL_CreateWindow("snoot-ps5", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, 0);
    if (!window) {
        SDL_Quit();
        return 2;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 3;
    }
    count = SDL_NumJoysticks();
    for (i = 0; i < count; i++) {
        SDL_Joystick *joy = SDL_JoystickOpen(i);
        if (joy) {
            SDL_JoystickClose(joy);
        }
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    rect.x = 100;
    rect.y = 100;
    rect.w = 200;
    rect.h = 150;
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_RenderFillRect(renderer, &rect);
    SDL_RenderPresent(renderer);
    SDL_Delay(100);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
