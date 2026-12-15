#pragma once

bool WRAP = true;
const float P_ALIVE = 0.2;

const int CELL_SIZE_IN_PIXELS = 12;
const unsigned int CONWAY_GAMES_HEIGHT = 100U;
const unsigned int CONWAY_GAMES_WIDTH = 100U;
const unsigned int CONWAY_MATRIX_SIZE = (CONWAY_GAMES_HEIGHT * CONWAY_GAMES_WIDTH);

using Grid = std::vector<std::vector<uint8_t>>;

class GameContext {
public:
	Grid front;
	Grid back;

	int generation;
};

inline int cntNeighboors(const GameContext& g, int y, int x) {  //Count the neighboors
    int cnt = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dy == 0 && dx == 0) continue;
            int ny = y + dy, nx = x + dx;
            if (WRAP) {
                ny = (ny + CONWAY_GAMES_HEIGHT) % CONWAY_GAMES_HEIGHT;
                nx = (nx + CONWAY_GAMES_WIDTH) % CONWAY_GAMES_WIDTH;
            }
            else if (ny < 0 || ny >= CONWAY_GAMES_HEIGHT || nx < 0 || nx >= CONWAY_GAMES_WIDTH) {
                continue;
            }

            cnt += g.front[ny][nx];
        }
    }

    return cnt;
}

inline void step(GameContext& g) {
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

inline void GameInit(GameContext& g) {
    SDL_srand(0);

    g.front.assign(CONWAY_GAMES_HEIGHT, std::vector<uint8_t>(CONWAY_GAMES_WIDTH));
    g.back.assign(CONWAY_GAMES_HEIGHT, std::vector<uint8_t>(CONWAY_GAMES_WIDTH));
    g.generation = 0;

    for (int y = 0; y < CONWAY_GAMES_HEIGHT; y++) {
        for (int x = 0; x < CONWAY_GAMES_WIDTH; x++) {
            //g.front[y][x] = (SDL_randf() <= P_ALIVE) ? 1 : 0;
            g.front[y][x] = 0;
        }
    }
}
