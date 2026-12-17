#pragma once

bool WRAP = true;
const float P_ALIVE = 0.2;

const int CELL_SIZE_IN_PIXELS = 12;
const unsigned int CONWAY_GAMES_HEIGHT = 100U;
const unsigned int CONWAY_GAMES_WIDTH = 100U;
const unsigned int CONWAY_MATRIX_SIZE = (CONWAY_GAMES_HEIGHT * CONWAY_GAMES_WIDTH);

using Cell = std::pair<int, int>;
using Grid = std::vector<std::vector<Cell>>;

class GameContext {
public:
	Grid front;
	Grid back;

	int generation;
    bool changeable = false;
};

inline int cntNeighboors(const GameContext& g, int y, int x) {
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

            cnt += (g.front[ny][nx].first == 1) ? 1 : 0;
        }
    }

    return cnt;
}

inline void chgNeighboors(GameContext& g, int y, int x) {
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int ny = y + dy, nx = dx + x;
            if (WRAP) {
                ny = (ny + CONWAY_GAMES_HEIGHT) % CONWAY_GAMES_HEIGHT;
                nx = (nx + CONWAY_GAMES_WIDTH) % CONWAY_GAMES_WIDTH;
            }
            else if (ny < 0 || ny >= CONWAY_GAMES_HEIGHT || nx < 0 || nx >= CONWAY_GAMES_WIDTH) {
                continue;
            }
            if (g.front[ny][nx].first == 1) {
                g.back[ny][nx].first = 2;
                g.back[ny][nx].second = 1;
            }
        }
    }
}

inline bool checkAge(GameContext& g, int y, int x) {
    return (g.front[y][x].second < 200);
}

inline void step(GameContext& g) {
    g.changeable = false;

    for (int y = 0; y < CONWAY_GAMES_HEIGHT; y++) {
        for (int x = 0; x < CONWAY_GAMES_WIDTH; x++) {
            if (g.front[y][x].first == 1) {
                int n = cntNeighboors(g, y, x);

                if (n == 3 || n == 2) {
                    g.back[y][x].first = 1;
                    g.back[y][x].second = g.front[y][x].second + 1;
                }
                else {
                    g.back[y][x].first = 0;
                    g.back[y][x].second = 0;
                }
            }
            else {
                int n = cntNeighboors(g, y, x);
                if (n == 3) {
                    g.back[y][x].first = 1;
                    g.back[y][x].second = 1;
                }
                else {
                    g.back[y][x].first = 0;
                    g.back[y][x].second = 0;
                }
            }
        }
    }

    for (int y = 0; y < CONWAY_GAMES_HEIGHT; y++) {
        for (int x = 0; x < CONWAY_GAMES_WIDTH; x++) {
            if (g.front[y][x].first == 2) {
                bool should_live = checkAge(g, y, x);
                if (should_live) {
                    g.back[y][x].first = g.front[y][x].first;
                    g.back[y][x].second = g.front[y][x].second + 1;
                    chgNeighboors(g, y, x);
                }
                else {
                    g.back[y][x].first = 0;
                    g.back[y][x].second = 0;
                }
            }
        }
    }

    Grid temp = g.front;
    g.front = g.back;
    g.back = temp;
    g.generation++;
}

inline void GameInit(GameContext& g) {
    SDL_srand(0);

    g.front.assign(CONWAY_GAMES_HEIGHT, std::vector<Cell>(CONWAY_GAMES_WIDTH));
    g.back.assign(CONWAY_GAMES_HEIGHT, std::vector<Cell>(CONWAY_GAMES_WIDTH));
    g.generation = 0;

    for (int y = 0; y < CONWAY_GAMES_HEIGHT; y++) {
        for (int x = 0; x < CONWAY_GAMES_WIDTH; x++) {
            g.front[y][x].second = 0;

            if (SDL_randf() < P_ALIVE) {
                g.front[y][x].first = 1;
                g.front[y][x].second = 1;
            }
            //g.front[y][x] = 0;
        }
    }

    g.changeable = true;
}
