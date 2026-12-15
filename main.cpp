#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <vector>
#include <string>

static bool pause = true;
static bool mouse = false;

const int  DELAY_MS = 100;
bool WRAP = true;
const float P_ALIVE = 0.2;

const int CELL_SIZE_IN_PIXELS = 12;
const unsigned int CONWAY_GAMES_HEIGHT = 100U;
const unsigned int CONWAY_GAMES_WIDTH = 100U;
const unsigned int CONWAY_MATRIX_SIZE = (CONWAY_GAMES_HEIGHT * CONWAY_GAMES_WIDTH);

const unsigned int WORD_HIEGHT = 100;

const unsigned int SDL_WINDOW_HEIGHT = (CELL_SIZE_IN_PIXELS * CONWAY_GAMES_HEIGHT) + WORD_HIEGHT;
const unsigned int SDL_WINDOW_WIDTH = (CELL_SIZE_IN_PIXELS *	CONWAY_GAMES_WIDTH);


using Grid = std::vector<std::vector<uint8_t>>;

struct GameContext {
    Grid front;
    Grid back;

    int generation = 0;
};

struct AppState {
    SDL_Window* window;
    SDL_Renderer* renderer;
    GameContext game;
    Uint64 last_step;
};

int cntNeighboors(const GameContext& g, int y, int x) {
    int cnt = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dy == 0 && dx == 0) continue;
            int ny = y + dy, nx = x + dx;
            if (WRAP) {
                ny = (ny + CONWAY_GAMES_HEIGHT) % CONWAY_GAMES_HEIGHT;
                nx = (nx + CONWAY_GAMES_WIDTH) % CONWAY_GAMES_WIDTH;
            }

            cnt += g.front[ny][nx];
        }
    }

    return cnt;
}

void step(GameContext& g) {
    for (int y = 0; y < CONWAY_GAMES_HEIGHT; y++) {
        for (int x = 0; x < CONWAY_GAMES_WIDTH; x++) {
            int n = cntNeighboors(g, y, x);

            if (g.front[y][x]) g.back[y][x] = (n == 2 || n == 3) ? 1 : 0;
            else g.back[y][x] = (n == 3) ? 1 : 0;
        }
    }

    Grid temp = g.front;
    g.front = g.back;
    g.back = temp;
    g.generation++;
}

static void set_rect_xy(SDL_FRect& r, short x, short y) {
    r.y = float(y * CELL_SIZE_IN_PIXELS);
    r.x = float(x * CELL_SIZE_IN_PIXELS);
}

void GameInit(GameContext& g) {
    SDL_srand(0);

    g.front.assign(CONWAY_GAMES_HEIGHT, std::vector<uint8_t>(CONWAY_GAMES_WIDTH));
    g.back.assign(CONWAY_GAMES_HEIGHT, std::vector<uint8_t>(CONWAY_GAMES_WIDTH));

    for (int y = 0; y < CONWAY_GAMES_HEIGHT; y++) {
        for (int x = 0; x < CONWAY_GAMES_WIDTH; x++) {
            //g.front[y][x] = (SDL_randf() <= P_ALIVE) ? 1 : 0;
            g.front[x][y] = 0;
        }
    }
}

SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[]) {
    SDL_SetAppMetadata("Conway life game", "1.0", "com.example.renderer-clear");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    AppState* as = new AppState{};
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
                as->last_step = SDL_GetTicks();
            }
            break;
        }
    }
    else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT) {
        if (pause) {
            float mouseX = event->button.x;
            float mouseY = event->button.y;

            int gridX = (int)(mouseX / CELL_SIZE_IN_PIXELS);
            int gridY = (int)(mouseY / CELL_SIZE_IN_PIXELS);

            auto& cell = as->game.front[gridY][gridX];
            cell = cell ? 0 : 1;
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

    if (!pause) {
        while ((now - as->last_step) >= DELAY_MS) {
            step(*gc);
            as->last_step += DELAY_MS;
        }
    }

    r.w = r.h = CELL_SIZE_IN_PIXELS;
    SDL_SetRenderDrawColor(as->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(as->renderer);
    for (i = 0; i < CONWAY_GAMES_HEIGHT; i++) {
        for (j = 0; j < CONWAY_GAMES_WIDTH; j++) {
            ct = gc->front[i][j];
            set_rect_xy(r, j, i);
            if (ct == 0) continue;
            else
                SDL_SetRenderDrawColor(as->renderer, 0, 128, 0, SDL_ALPHA_OPAQUE);
            SDL_RenderFillRect(as->renderer, &r);
        }
    }

    SDL_SetRenderDrawColor(as->renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
    SDL_RenderDebugText(as->renderer, 0, 1236, "Press SPACE to pause.");
    SDL_RenderDebugText(as->renderer, 0, 1248, "Press ESC to quit.");
    SDL_RenderDebugText(as->renderer, 0, 1260, "Press Enter to get next Gen.");
    SDL_RenderDebugText(as->renderer, 0, 1272, "Press MOUSE1 to change the cell's state.");
    std::string gen = "Gen: " + std::to_string(as->game.generation);
    const char* Gen = gen.c_str();
    SDL_RenderDebugText(as->renderer, 0, 1290, Gen);

    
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