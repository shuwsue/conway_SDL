#define SDL_MAIN_USE_CALLBACKS 1

#include "conwaySDL.h"

static bool pause = true;
const int  DELAY_MS = 100;
static unsigned int Max_time = 200;
static bool is_win = true;

const unsigned int WORD_HIEGHT = 100;
const unsigned int SDL_WINDOW_HEIGHT = (CELL_SIZE_IN_PIXELS * CONWAY_GAMES_HEIGHT) + WORD_HIEGHT;
const unsigned int SDL_WINDOW_WIDTH = (CELL_SIZE_IN_PIXELS *	CONWAY_GAMES_WIDTH);

struct AppState {
    SDL_Window* window;
    SDL_Renderer* renderer;
    GameContext game;
    SaveSystem sav;
    Uint64 last_step;

    AppState() : sav(game) {}
};



static void set_rect_xy(SDL_FRect& r, short x, short y) {
    r.y = float(y * CELL_SIZE_IN_PIXELS);
    r.x = float(x * CELL_SIZE_IN_PIXELS);
}


SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
    SDL_SetAppMetadata("Conway life game", "1.0", "com.example.renderer-clear");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    AppState* as = new AppState {};
    if (!as) {
        return SDL_APP_FAILURE;
    }

    *appstate = as;

    if (!SDL_CreateWindowAndRenderer("conway", SDL_WINDOW_WIDTH, SDL_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE, &as->window, &as->renderer)) {
        SDL_Log("Couldn't initialize Swindw/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_SetRenderLogicalPresentation(as->renderer, SDL_WINDOW_WIDTH, SDL_WINDOW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    GameInit(as->game);
    as->sav.save();

    as->last_step = SDL_GetTicks();

    return SDL_APP_CONTINUE;
}



SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
    AppState* as = (AppState*)appstate;

    if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat) {
        switch (event->key.key) {
        case SDLK_SPACE:
            pause = !pause;
            as->last_step = SDL_GetTicks();
            break;

        case SDLK_ESCAPE:
            return SDL_APP_SUCCESS;
        case SDLK_RETURN:
            if (pause) {
                step(as->game);
                as->sav.save();
                as->last_step = SDL_GetTicks();
            }
            break;
        case SDLK_BACKSPACE:
            if (pause) {
                as->sav.undo();
            }
            break;
        case SDLK_Y:
            if (pause) {
                as->sav.redo();
            }
            break;
        case SDLK_R:
            if (pause) {
                as->sav.reset();
            }
            break;
        }
        
    }
    else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT) {
        if (!as->game.changeable) {
            return SDL_APP_CONTINUE;
        }

        if (pause) {
            float mouseX = event->button.x;
            float mouseY = event->button.y;
            const float gridPixelWidth = CELL_SIZE_IN_PIXELS * CONWAY_GAMES_WIDTH;
            const float gridPixelHeight = CELL_SIZE_IN_PIXELS * CONWAY_GAMES_HEIGHT;

            if (mouseX >= 0 && mouseY >= 0 && mouseX < gridPixelWidth && mouseY < gridPixelHeight) {
                int gridX = static_cast<int>(mouseX / CELL_SIZE_IN_PIXELS);
                int gridY = static_cast<int>(mouseY / CELL_SIZE_IN_PIXELS);

                auto& cell = as->game.front[gridY][gridX];
                switch (cell.first) {
                case 0:
                    cell.first = 2;
                    cell.second = 1;
                    break;
                case 1:
                    break;
                case 2:
                    cell.first = 0;
                    cell.second = 0;
                    break;
                }
                as->sav.save();
            }
        }
    }

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    AppState* as = (AppState*)appstate;
    GameContext* gc = &(as->game);
    const Uint64 now = SDL_GetTicks();

    SDL_FRect r;
    unsigned i;
    unsigned j;
    int ct;

    if ((!pause) && as->game.generation <= Max_time) {
        while ((now - as->last_step) >= DELAY_MS) {
            step(*gc);
            as->sav.save();
            as->last_step += DELAY_MS;
        }
    }

    r.w = r.h = CELL_SIZE_IN_PIXELS;
    SDL_SetRenderDrawColor(as->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(as->renderer);
    for (i = 0; i < CONWAY_GAMES_HEIGHT; i++) {
        for (j = 0; j < CONWAY_GAMES_WIDTH; j++) {
            ct = gc->front[i][j].first;
            set_rect_xy(r, j, i);
            if (ct == 0) continue;
            else if (ct == 1)
                SDL_SetRenderDrawColor(as->renderer, 0, 128, 0, SDL_ALPHA_OPAQUE);
            else 
                SDL_SetRenderDrawColor(as->renderer, 128, 0, 0, SDL_ALPHA_OPAQUE);
            SDL_RenderFillRect(as->renderer, &r);
        }
    }

    if (as->game.generation <= Max_time) {
        SDL_SetRenderDrawColor(as->renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
        SDL_RenderDebugText(as->renderer, 0, 1236, "Press SPACE to pause.");
        SDL_RenderDebugText(as->renderer, 0, 1248, "Press ESC to quit.");
        SDL_RenderDebugText(as->renderer, 0, 1260, "Enter: step | Backspace: undo | Y: redo");
        SDL_RenderDebugText(as->renderer, 0, 1272, "Mouse1: toggle cell | R: reset");
        std::string gen = "Gen: " + std::to_string(as->game.generation);
        const char* Gen = gen.c_str();
        SDL_RenderDebugText(as->renderer, 0, 1290, Gen);
    }
    else {
        pause = true;
        SDL_SetRenderDrawColor(as->renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
        SDL_RenderDebugText(as->renderer, 0, 1236, "Game ends");
        for (int i = 0; i < CONWAY_GAMES_HEIGHT; i++) {
            for (int j = 0; j < CONWAY_GAMES_WIDTH; j++) {
                if (as->game.front[i][j].first == 1) {
                    is_win = false;
                    break;
                }
            }
            if (!is_win) {
                break;
            }
        }
        if (is_win)
            SDL_RenderDebugText(as->renderer, 0, 1248, "You win");
        else
            SDL_RenderDebugText(as->renderer, 0, 1248, "You lose");
    }

    
    SDL_RenderPresent(as->renderer);

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult result) {
    if (appstate != NULL) {
        AppState* as = (AppState*)appstate;
        SDL_DestroyRenderer(as->renderer);
        SDL_DestroyWindow(as->window);
        delete as;
    }
}