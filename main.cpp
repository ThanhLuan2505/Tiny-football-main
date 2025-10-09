// main_fixed.cpp
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <iostream>
#include <cmath>
#include <string>

using namespace std;

// Kích thước cửa sổ
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const int PLAYER_RADIUS = 15;

// Kích thước sân bóng
const int FIELD_WIDTH = 1100;
const int FIELD_HEIGHT = 600;

const int FIELD_X = (WINDOW_WIDTH - FIELD_WIDTH) / 2; // từ bên trái đến cạnh trái sân bóng
const int FIELD_Y = (WINDOW_HEIGHT - FIELD_HEIGHT - 30); //từ đỉnh xuống cạnh trên sân bóng

// giới hạn FPS
const int FPS = 60;
const int frameDelay = 1000 / FPS;

// khung thành
const int GOAL_WIDTH = 30;
const int GOAL_HEIGHT = 150;
const int GOAL_Y = (FIELD_HEIGHT - GOAL_HEIGHT) / 2;

SDL_Rect goal1 = {FIELD_X-20, FIELD_Y + GOAL_Y, GOAL_WIDTH, GOAL_HEIGHT};
SDL_Rect goal2 = {FIELD_X + FIELD_WIDTH - GOAL_WIDTH + 20, FIELD_Y + GOAL_Y, GOAL_WIDTH, GOAL_HEIGHT};

Uint32 frameStart;
int frameTime;

bool controlAlly1 = false;
bool controlAlly2 = false;


struct Player
{
    int x, y;
    float dx, dy;
    float speed;
    SDL_Color color;
    bool boosted;
    bool timestop;
    Uint32 boostStartTime;
    Uint32 stopStartTime;
    Uint32 boostCooldown;
};

struct PowerUp {
    int x, y;
    bool active;
    Uint32 spawnTime;
    int duration; // tồn tại bao lâu
};

enum GameMode {
    PLAYER_VS_PLAYER,
    PLAYER_VS_COMPUTER
};

void showInstruction(SDL_Renderer* renderer, TTF_Font* font, TTF_Font* fontLarge);

void movePlayer1(Player &player, Player &otherPlayer, const Uint8 *keys) 
{
    int newX = player.x;
    int newY = player.y;

    if (keys[SDL_SCANCODE_X] && !player.boosted && SDL_GetTicks() > player.boostCooldown) 
    {
        player.speed *= 2;
        player.boosted = true;
        player.boostStartTime = SDL_GetTicks();
    }

    if (player.boosted && SDL_GetTicks() - player.boostStartTime > 5000) 
    {
        player.speed /= 2;
        player.boosted = false;
        player.boostCooldown = SDL_GetTicks() + 5000;
    }

    if (keys[SDL_SCANCODE_W] && player.y - player.speed >= FIELD_Y + PLAYER_RADIUS - 30) newY -= player.speed;
    if (keys[SDL_SCANCODE_S] && player.y + player.speed <= FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS + 30) newY += player.speed;
    if (keys[SDL_SCANCODE_A] && player.x - player.speed >= FIELD_X + PLAYER_RADIUS -30) newX -= player.speed;
    if (keys[SDL_SCANCODE_D] && player.x + player.speed <= FIELD_X + FIELD_WIDTH - PLAYER_RADIUS + 30) newX += player.speed;

    int dx = newX - otherPlayer.x;
    int dy = newY - otherPlayer.y;
    int distance = sqrt(dx*dx + dy*dy);

    if (distance >= PLAYER_RADIUS * 2) 
    {
        player.x = newX;
        player.y = newY;
    }
}

void movePlayer2(Player &player, Player &otherPlayer, const Uint8 *keys) 
{
    int newX = player.x;
    int newY = player.y;

    if (keys[SDL_SCANCODE_RSHIFT] && !player.boosted && SDL_GetTicks() > player.boostCooldown) 
    {
        player.speed *= 2;
        player.boosted = true;
        player.boostStartTime = SDL_GetTicks();
    }

    if (player.boosted && SDL_GetTicks() - player.boostStartTime > 5000) 
    {
        player.speed /= 2;
        player.boosted = false;
        player.boostCooldown = SDL_GetTicks() + 5000;
    }

    if (keys[SDL_SCANCODE_UP] && player.y - player.speed >= FIELD_Y + PLAYER_RADIUS - 30) newY -= player.speed;
    if (keys[SDL_SCANCODE_DOWN] && player.y + player.speed <= FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS + 30) newY += player.speed;
    if (keys[SDL_SCANCODE_LEFT] && player.x - player.speed >= FIELD_X + PLAYER_RADIUS - 30) newX -= player.speed;
    if (keys[SDL_SCANCODE_RIGHT] && player.x + player.speed <= FIELD_X + FIELD_WIDTH - PLAYER_RADIUS + 30) newX += player.speed;

    int dx = newX - otherPlayer.x;
    int dy = newY - otherPlayer.y;
    int distance = sqrt(dx*dx + dy*dy);

    if (distance >= PLAYER_RADIUS * 2) 
    {
        player.x = newX;
        player.y = newY;
    }
}

bool checkCollision(Player &player, Player &ball) 
{
    int dx = player.x - ball.x;
    int dy = player.y - ball.y;
    int distance = sqrt(dx*dx + dy*dy);

    if (distance <= PLAYER_RADIUS * 2) 
    {
        // Tốc độ khi bóng va chạm với người chơi
        ball.speed = 4;
        return true;
    }

    return false;
}

void moveBall(Player &ball) {
    float newXf = ball.x + ball.dx * ball.speed;
    float newYf = ball.y + ball.dy * ball.speed;

    // kiểm tra biên ngang
    if (newXf - PLAYER_RADIUS < FIELD_X) {
        newXf = FIELD_X + PLAYER_RADIUS;
        ball.dx = -ball.dx;
    } else if (newXf + PLAYER_RADIUS > FIELD_X + FIELD_WIDTH) {
        newXf = FIELD_X + FIELD_WIDTH - PLAYER_RADIUS;
        ball.dx = -ball.dx;
    }

    // kiểm tra biên đứng
    if (newYf - PLAYER_RADIUS < FIELD_Y) {
        newYf = FIELD_Y + PLAYER_RADIUS;
        ball.dy = -ball.dy;
    } else if (newYf + PLAYER_RADIUS > FIELD_Y + FIELD_HEIGHT) {
        newYf = FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS;
        ball.dy = -ball.dy;
    }

    ball.x = int(round(newXf));
    ball.y = int(round(newYf));

    ball.speed *= 0.94f;
    if (ball.speed < 0.08f) ball.speed = 0;
}

void fadeOut(SDL_Renderer* renderer, int duration) {
    Uint32 start = SDL_GetTicks();
    Uint32 now;

    while (true) {
        now = SDL_GetTicks();
        Uint32 elapsed = now - start;

        if (elapsed > (Uint32)duration) break;

        int alpha = (int)(255.0f * elapsed / duration);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, alpha);
        SDL_RenderFillRect(renderer, NULL);
        SDL_RenderPresent(renderer);

        SDL_Delay(16);
    }
}

void checkPlayerCollision(Player &p1, Player &p2)
{
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    float dist = sqrt(dx * dx + dy * dy);
    float minDist = PLAYER_RADIUS * 2;

    if (dist < minDist && dist > 0.0f) {
        float overlap = 0.5f * (minDist - dist);

        // Chuẩn hóa vector hướng
        float nx = dx / dist;
        float ny = dy / dist;

        // Đẩy mỗi cầu thủ ra xa nhau một nửa
        p1.x -= overlap * nx;
        p1.y -= overlap * ny;
        p2.x += overlap * nx;
        p2.y += overlap * ny;

        // Phản lực nhẹ (làm cho cảm giác “bật” ra)
        float push = 0.4f;
        p1.dx -= nx * push;
        p1.dy -= ny * push;
        p2.dx += nx * push;
        p2.dy += ny * push;
    }
}


void drawCircle(SDL_Renderer *renderer, int centerX, int centerY, int radius) 
{
    for (int w = 0; w < radius * 2; w++) 
    {
        for (int h = 0; h < radius * 2; h++) 
        {
            int dx = radius - w;
            int dy = radius - h;
            if ((dx*dx + dy*dy) <= (radius * radius)) 
            {
                SDL_RenderDrawPoint(renderer, centerX + dx, centerY + dy);
            }
        }
    }
}

void moveComputer(Player &computer, Player &ball, const Uint8 *keys)
{
    float dx, dy;
    float distance;
    if (keys[SDL_SCANCODE_Z]) 
    {
        ball.speed = 1.5 ;
        ball.y+= 20 ;
    }
    if (keys[SDL_SCANCODE_C] && !computer.timestop) 
    {
        computer.speed /=100 ; 
        computer.timestop = true ; 
        computer.stopStartTime = SDL_GetTicks();
    }
    if (computer.timestop &&  SDL_GetTicks() - computer.stopStartTime  > 2000 ) 
    {
        computer.speed *= 100;
        computer.timestop = false;
    }

    if (checkCollision(computer, ball))
    {
        dx = goal1.x - ball.x;
        dy = (goal1.y + goal1.h / 2) - ball.y;

        distance = sqrt(dx * dx + dy * dy);

        if (distance > 0) {
            dx /= distance;
            dy /= distance;
        }

        ball.dx = dx * ball.speed;
        ball.dy = dy * ball.speed;
    }
    else
    {
        if((computer.x-goal1.x) < (ball.x-goal1.x+PLAYER_RADIUS*2) ){
            dx = ball.x - computer.x+PLAYER_RADIUS*2;
            distance = sqrt(dx * dx);
            if (distance > 0) {
               dx /= distance;
            }

            int newX = computer.x + dx * computer.speed;
            newX = max(FIELD_X + PLAYER_RADIUS, min(newX, FIELD_X + FIELD_WIDTH - PLAYER_RADIUS));
            computer.x = newX;
        }
        else if((computer.x-goal1.x) == (ball.x-goal1.x+PLAYER_RADIUS*2)){
            int gg = (ball.y-goal1.y);
            int zz = (ball.x-goal1.x);
            int tt = sqrt(gg * gg + zz * zz);
            if (tt == 0) tt = 1;
            gg = gg/tt;

            dy = ball.y-computer.y + gg*PLAYER_RADIUS*2 ;
            
            distance = sqrt(dy * dy);
            if (distance > 0) {
            dy /= distance;
            }

            int newY = computer.y + dy * computer.speed;
            newY = max(FIELD_Y + PLAYER_RADIUS, min(newY, FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS));
            computer.y = newY;
        }
        else {
            dx = ball.x - computer.x + PLAYER_RADIUS*2;
            dy = ball.y - computer.y ;
            distance = sqrt(dx * dx + dy * dy);
            if (distance > 0) {
            dx /= distance;
            dy /= distance;
            }

            int newX = computer.x + dx * computer.speed;
            int newY = computer.y + dy * computer.speed;

            newX = max(FIELD_X + PLAYER_RADIUS, min(newX, FIELD_X + FIELD_WIDTH - PLAYER_RADIUS));
            newY = max(FIELD_Y + PLAYER_RADIUS, min(newY, FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS));

            computer.x = newX;
            computer.y = newY;
        }      
    } 
}

void drawPlayer(SDL_Renderer *renderer, Player &player, bool isControlled=false)
{
        if (isControlled) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        drawCircle(renderer, player.x, player.y, PLAYER_RADIUS + 8);
    }

    if (player.boosted) {
        SDL_SetRenderDrawColor(renderer, 255, 215, 0, 200); // vàng gold
        drawCircle(renderer, player.x, player.y, PLAYER_RADIUS + 6);
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    drawCircle(renderer, player.x, player.y, PLAYER_RADIUS + 3);

    SDL_SetRenderDrawColor(renderer, player.color.r, player.color.g, player.color.b, player.color.a);
    drawCircle(renderer, player.x, player.y, PLAYER_RADIUS);
}

void drawBallWithShadow(SDL_Renderer *renderer, Player &ball) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 100);
    drawCircle(renderer, ball.x + 3, ball.y + 3, PLAYER_RADIUS);

    if (abs(ball.dx) + abs(ball.dy) > 5) {
        SDL_SetRenderDrawColor(renderer, 200, 200, 200, 100);
        drawCircle(renderer, ball.x - ball.dx * 2, ball.y - ball.dy * 2, PLAYER_RADIUS);
    }

    SDL_SetRenderDrawColor(renderer, 240, 240, 240, 255);
    drawCircle(renderer, ball.x, ball.y, PLAYER_RADIUS);

    SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
    for (int r = PLAYER_RADIUS-1; r <= PLAYER_RADIUS; r++) {
        for (int w = -r; w <= r; w++) {
            for (int h = -r; h <= r; h++) {
                if (w*w + h*h <= r*r && w*w + h*h >= (r-1)*(r-1)) {
                    SDL_RenderDrawPoint(renderer, ball.x + w, ball.y + h);
                }
            }
        }
    }

    SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
    drawCircle(renderer, ball.x, ball.y, PLAYER_RADIUS/3);

    drawCircle(renderer, ball.x - PLAYER_RADIUS/2, ball.y, PLAYER_RADIUS/4);
    drawCircle(renderer, ball.x + PLAYER_RADIUS/2, ball.y, PLAYER_RADIUS/4);
    drawCircle(renderer, ball.x, ball.y - PLAYER_RADIUS/2, PLAYER_RADIUS/4);
    drawCircle(renderer, ball.x, ball.y + PLAYER_RADIUS/2, PLAYER_RADIUS/4);
}

bool checkGoal(SDL_Rect &goal, Player &ball) 
{
    if (ball.x - PLAYER_RADIUS < goal.x + goal.w &&
        ball.x + PLAYER_RADIUS > goal.x &&
        ball.y - PLAYER_RADIUS < goal.y + goal.h &&
        ball.y + PLAYER_RADIUS > goal.y) 
    {
        return true;
    }
    return false;
}

enum EndResult { END_QUIT, END_RESTART, END_MENU };

EndResult showEndScreen(SDL_Renderer* renderer, TTF_Font* fontLarge,
                        int player1Score, int player2Score, GameMode gameMode) {
    bool endRunning = true;
    SDL_Event event;
    std::string message;

    if (player1Score > player2Score) message = "Player 1 - Satij Wins!";
    else if (player2Score > player1Score)
        message = (gameMode == PLAYER_VS_PLAYER) ? "Player 2 - Kim Wins!" : "Computer - Kim Wins!";
    else message = "It's a Draw! Let's enjoy football";

    while (endRunning) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) return END_QUIT;

            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_q) return END_QUIT;
                if (event.key.keysym.sym == SDLK_r) return END_RESTART;
                if (event.key.keysym.sym == SDLK_m) return END_MENU;
            }
        }

        // Nền
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
        SDL_RenderClear(renderer);

        SDL_Color textColor = {255, 255, 0, 255};
        SDL_Surface* surface = TTF_RenderText_Solid(fontLarge, message.c_str(), textColor);
        if (surface) {
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surface);
            SDL_Rect rect = {WINDOW_WIDTH / 2 - surface->w / 2, WINDOW_HEIGHT / 2 - surface->h / 2 - 80,
                             surface->w, surface->h};
            SDL_FreeSurface(surface);
            SDL_RenderCopy(renderer, tex, NULL, &rect);
            SDL_DestroyTexture(tex);
        }

        // Hiển thị hướng dẫn
        SDL_Color infoColor = {255, 255, 255, 255};
        const char* infoLines[] = {
            "[R]  Play Again",
            "[M]  Back to Menu",
            "[Q]  Quit Game"
        };

        int y = WINDOW_HEIGHT / 2 + 20;
        for (int i = 0; i < 3; i++) {
            SDL_Surface* infoSurface = TTF_RenderText_Solid(fontLarge, infoLines[i], infoColor);
            if (infoSurface) {
                SDL_Texture* infoTex = SDL_CreateTextureFromSurface(renderer, infoSurface);
                SDL_Rect infoRect = {WINDOW_WIDTH / 2 - infoSurface->w / 2, y, infoSurface->w, infoSurface->h};
                SDL_FreeSurface(infoSurface);
                SDL_RenderCopy(renderer, infoTex, NULL, &infoRect);
                SDL_DestroyTexture(infoTex);
            }
            y += 60;
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    return END_QUIT;
}


GameMode showMenu(SDL_Renderer *renderer, TTF_Font *font, TTF_Font *fontLarge) {
    bool quit = false;
    SDL_Event e;
    int selected = 0;
    GameMode gameMode = PLAYER_VS_PLAYER;
    bool showInstructions = false;

    SDL_Color normalColor = {255, 255, 255, 255};
    SDL_Color highlightColor = {255, 215, 0, 255};
    SDL_Color titleColor = {220, 20, 60, 255};

    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                quit = true;
                gameMode = PLAYER_VS_PLAYER;
                return gameMode;
            }
            if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_UP) {
                    selected = (selected - 1 + 3) % 3;
                } else if (e.key.keysym.sym == SDLK_DOWN) {
                    selected = (selected + 1) % 3;
                } else if (e.key.keysym.sym == SDLK_RETURN) {
                    if (selected == 0) gameMode = PLAYER_VS_PLAYER;
                    else if (selected == 1) gameMode = PLAYER_VS_COMPUTER;
                    else if (selected == 2) {
                        showInstruction(renderer, font, fontLarge);
                    }
                    quit = true;
                }
            }
        }

        for (int y = 0; y < WINDOW_HEIGHT; y++) {
            Uint8 r = 25 - (25.0f * y / WINDOW_HEIGHT);  
            Uint8 g = 25 - (25.0f * y / WINDOW_HEIGHT);  
            Uint8 b = 112 - (48.0f * y / WINDOW_HEIGHT); 
            SDL_SetRenderDrawColor(renderer, r, g, b, 255);
            SDL_RenderDrawLine(renderer, 0, y, WINDOW_WIDTH, y);
        }

        SDL_Surface* titleSurface = TTF_RenderText_Solid(fontLarge, "League of 6h50", titleColor);
        if (titleSurface) {
            SDL_Texture* titleTex = SDL_CreateTextureFromSurface(renderer, titleSurface);
            SDL_Rect titleRect = {WINDOW_WIDTH/2 - titleSurface->w/2, 80, titleSurface->w, titleSurface->h};
            SDL_FreeSurface(titleSurface);
            if (titleTex) {
                SDL_RenderCopy(renderer, titleTex, NULL, &titleRect);
                SDL_DestroyTexture(titleTex);
            }
        }

        const char* menuItems[3] = {"Player vs Player", "Player vs Computer", "Instruction"};

        for (int i = 0; i < 3; i++) {
            SDL_Surface* textSurface = nullptr;
            SDL_Color color = normalColor;

            if (selected == i) {
                if ((SDL_GetTicks()/500) % 2 == 0) {
                    color = highlightColor;
                }
                textSurface = TTF_RenderText_Solid(fontLarge, menuItems[i], color);
            } else {
                textSurface = TTF_RenderText_Solid(font, menuItems[i], color);
            }

            if (textSurface) {
                SDL_Texture* textTex = SDL_CreateTextureFromSurface(renderer, textSurface);
                SDL_Rect textRect = {WINDOW_WIDTH/2 - textSurface->w/2, 200 + i*80, textSurface->w, textSurface->h};
                SDL_FreeSurface(textSurface);
                if (textTex) {
                    SDL_RenderCopy(renderer, textTex, NULL, &textRect);
                    SDL_DestroyTexture(textTex);
                }
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    return gameMode;
}

void showInstruction(SDL_Renderer* renderer, TTF_Font* font, TTF_Font* fontLarge) {
    bool running = true;
    SDL_Event e;

    const char* lines[] = {
        "Player 1: WASD to move, X to Boost",
        "Player 2: Arrows to move, RSHIFT to Boost",
        "Press ESC to Pause / Resume",
        "Press Q to Quit Game",
        "Press ENTER to go back"
    };
    int n = sizeof(lines)/sizeof(lines[0]);

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) return;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_RETURN) running = false;
        }

        SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
        SDL_RenderClear(renderer);

        SDL_Color titleColor = {255, 215, 0, 255};
        SDL_Surface* titleSurface = TTF_RenderText_Solid(fontLarge, "Instruction", titleColor);
        if (titleSurface) {
            SDL_Texture* titleTex = SDL_CreateTextureFromSurface(renderer, titleSurface);
            SDL_Rect titleRect = {WINDOW_WIDTH/2 - titleSurface->w/2, 50, titleSurface->w, titleSurface->h};
            SDL_FreeSurface(titleSurface);
            SDL_RenderCopy(renderer, titleTex, NULL, &titleRect);
            SDL_DestroyTexture(titleTex);
        }

        int y = 150;
        for (int i=0; i<n; i++) {
            SDL_Color c = {255, 255, 255, 255};
            SDL_Surface* surf = TTF_RenderText_Solid(font, lines[i], c);
            if (surf) {
                SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_Rect rect = {WINDOW_WIDTH/2 - surf->w/2, y, surf->w, surf->h};
                SDL_FreeSurface(surf);
                SDL_RenderCopy(renderer, tex, NULL, &rect);
                SDL_DestroyTexture(tex);
            }
            y += 50;
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
}


void spawnPowerUp(PowerUp &p) {
    p.x = FIELD_X + PLAYER_RADIUS + rand() % (FIELD_WIDTH - 2*PLAYER_RADIUS);
    p.y = FIELD_Y + PLAYER_RADIUS + rand() % (FIELD_HEIGHT - 2*PLAYER_RADIUS);
    p.active = true;
    p.spawnTime = SDL_GetTicks();
}

bool checkPowerUpCollision(Player &player, PowerUp &p) {
    if (!p.active) return false;
    int dx = player.x - p.x;
    int dy = player.y - p.y;
    int dist = sqrt(dx*dx + dy*dy);
    return (dist < PLAYER_RADIUS * 2);
}

int main(int argc, char** argv)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        cout << "SDL_Init Error: " << SDL_GetError() << endl;
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Tiny Football", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    if (!window) {
        cout << "SDL_CreateWindow Error: " << SDL_GetError() << endl;
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        cout << "SDL_CreateRenderer Error: " << SDL_GetError() << endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Player player1 = {WINDOW_WIDTH / 4, WINDOW_HEIGHT / 2, 0, 0, 4, {220,20,60,255}, false, false, 0, 0, 0};
    Player player2 = {WINDOW_WIDTH * 3 / 4, WINDOW_HEIGHT / 2, 0, 0, 4, {30,144,255,255}, false, false, 0, 0, 0};

    Player ball = {WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, 0, 0, 2, {255, 255, 255, 255}};

// Đồng đội random đứng yên cho player1
Player ally1 = {
    FIELD_X + rand() % (FIELD_WIDTH / 2),
    FIELD_Y + rand() % FIELD_HEIGHT,
    0, 0, 4.0f,                  // tốc độ giống player1
    {220, 20, 60, 255},          // cùng màu với player1
    false, false, 0, 0, 0
};

// Đồng đội random đứng yên cho player2
Player ally2 = {
    FIELD_X + FIELD_WIDTH / 2 + rand() % (FIELD_WIDTH / 2),
    FIELD_Y + rand() % FIELD_HEIGHT,
    0, 0, 4.0f,                  // tốc độ giống player2
    {30, 144, 255, 255},         // cùng màu với player2
    false, false, 0, 0, 0
};


    // Ai đang được điều khiển
    Player* ctrl1 = &player1;
    Player* ctrl2 = &player2;


    PowerUp speedBoost = {0, 0, false, 0, 8000};
    Uint32 lastSpawn = 0;

    if (TTF_Init() == -1) 
    {
        cout << "TTF_Init: " << TTF_GetError() << endl;
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    TTF_Font* font = TTF_OpenFont("./font/AldotheApache.ttf", 24);
    if (font == NULL) 
    {
        cout << "TTF_OpenFont (24): " << TTF_GetError() << endl;
    }
    TTF_Font* largefont = TTF_OpenFont("./font/AldotheApache.ttf", 48);
    if (largefont == NULL) 
    {
        cout << "TTF_OpenFont (48): " << TTF_GetError() << endl;
    }

    GameMode gameMode = showMenu(renderer, font, largefont);

    bool isRunning = true,  paused = false;
    int player2Score =0, player1Score = 0;
    bool showGoalText = false;
    Uint32 goalStartTime = 0;
    std::string goalMessage = "";

    Uint32 gameDuration = 60;
    Uint32 start = SDL_GetTicks();

    while (isRunning) 
    {
        frameStart = SDL_GetTicks();

        SDL_Event event;
while (SDL_PollEvent(&event)) 
{
    if (event.type == SDL_QUIT) 
    {
        isRunning = false;
    }
    else if (event.type == SDL_KEYDOWN) 
    {
        if (event.key.keysym.sym == SDLK_ESCAPE) {
            paused = !paused;
        }
        if (event.key.keysym.sym == SDLK_TAB) {
            ctrl1 = (ctrl1 == &player1) ? &ally1 : &player1;
        }
        if (event.key.keysym.sym == SDLK_RCTRL && gameMode == PLAYER_VS_PLAYER) {
            ctrl2 = (ctrl2 == &player2) ? &ally2 : &player2;
        }
    }
}


        if (paused) {
            SDL_Color textColor = {255,255,255,255};
            SDL_Surface* pauseSurface = TTF_RenderText_Solid(font, "PAUSED - ESC=Resume, Q=Quit", textColor);
            if (pauseSurface) {
                SDL_Texture* pauseTex = SDL_CreateTextureFromSurface(renderer, pauseSurface);
                SDL_FreeSurface(pauseSurface);
                if (pauseTex) {
                    SDL_Rect pauseRect = {WINDOW_WIDTH/2 - 200, WINDOW_HEIGHT/2 - 30, 400, 60};
                    SDL_RenderCopy(renderer, pauseTex, NULL, &pauseRect);
                    SDL_DestroyTexture(pauseTex);
                }
            }
            SDL_RenderPresent(renderer);

            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            if (keys[SDL_SCANCODE_Q]) isRunning = false;
            SDL_Delay(100);
            continue;
        }

        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        // Di chuyển dựa trên cầu thủ đang được chọn điều khiển
        movePlayer1(*ctrl1, *ctrl2, keys);

        if (gameMode == PLAYER_VS_PLAYER) {
            movePlayer2(*ctrl2, *ctrl1, keys);
        } else {
            moveComputer(player2, ball, keys);
        }



        moveBall(ball);

// Reset boost nếu hết thời gian
if (player1.boosted && SDL_GetTicks() - player1.boostStartTime > 5000) {
    player1.speed /= 2;
    player1.boosted = false;
    player1.boostCooldown = SDL_GetTicks() + 5000;
}

if (player2.boosted && SDL_GetTicks() - player2.boostStartTime > 5000) {
    player2.speed /= 2;
    player2.boosted = false;
    player2.boostCooldown = SDL_GetTicks() + 5000;
}

        
        if (checkCollision(player1, ball)) 
        {
            int dx = ball.x - player1.x;
            int dy = ball.y - player1.y;
            int distance = sqrt(dx*dx + dy*dy);
            if (distance == 0) { dx = 1; dy = 0; distance = 1; }

            ball.dx = ball.speed * dx / distance;
            ball.dy = ball.speed * dy / distance;
        }
        if (checkCollision(player2, ball)) 
        {
            int dx = ball.x - player2.x;
            int dy = ball.y - player2.y;
            int distance = sqrt(dx*dx + dy*dy);
            if (distance == 0) { dx = 1; dy = 0; distance = 1; }

            ball.dx = ball.speed * dx / distance;
            ball.dy = ball.speed * dy / distance;
        }

                if (checkCollision(ally1, ball)) 
        {
            int dx = ball.x - ally1.x;
            int dy = ball.y - ally1.y;
            int distance = sqrt(dx*dx + dy*dy);
            if (distance == 0) { dx = 1; dy = 0; distance = 1; }

            ball.dx = ball.speed * dx / distance;
            ball.dy = ball.speed * dy / distance;
        }

                if (gameMode == PLAYER_VS_PLAYER && checkCollision(ally2, ball)) 
        {
            int dx = ball.x - ally2.x;
            int dy = ball.y - ally2.y;
            int distance = sqrt(dx*dx + dy*dy);
            if (distance == 0) { dx = 1; dy = 0; distance = 1; }

            ball.dx = ball.speed * dx / distance;
            ball.dy = ball.speed * dy / distance;
        }



        if (checkGoal(goal1, ball)) 
        {
            player2Score++;
            showGoalText = true;
            goalStartTime = SDL_GetTicks();
            goalMessage = "GOAL! Player 2";
            ball.x = WINDOW_WIDTH / 2;
            ball.y = WINDOW_HEIGHT / 2;
            ball.dx = 0;
            ball.dy = 0;
            player1.x = WINDOW_WIDTH / 4;
            player1.y = WINDOW_HEIGHT / 2;
            player2.x = WINDOW_WIDTH * 3 / 4;
            player2.y = WINDOW_HEIGHT / 2;
        }
        if (checkGoal(goal2, ball)) 
        {
            player1Score++;
            showGoalText = true;
            goalStartTime = SDL_GetTicks();
            goalMessage = "GOAL! Player 1";
            ball.x = WINDOW_WIDTH / 2;
            ball.y = WINDOW_HEIGHT / 2;
            ball.dx = 0;
            ball.dy = 0;
            player1.x = WINDOW_WIDTH / 4;
            player1.y = WINDOW_HEIGHT / 2;
            player2.x = WINDOW_WIDTH * 3 / 4;
            player2.y = WINDOW_HEIGHT / 2;
        }

        if (!speedBoost.active && SDL_GetTicks() - lastSpawn > 10000) {
            spawnPowerUp(speedBoost);
            lastSpawn = SDL_GetTicks();
        }

        if (speedBoost.active) {
            if (SDL_GetTicks() - speedBoost.spawnTime > speedBoost.duration) {
                speedBoost.active = false;
            } else {
if (speedBoost.active) {
    // hết thời gian tồn tại thì biến mất
    if (SDL_GetTicks() - speedBoost.spawnTime > speedBoost.duration) {
        speedBoost.active = false;
    } else {
        // Player 1 ăn PU
        if (checkPowerUpCollision(player1, speedBoost)) {
            if (!player1.boosted) player1.speed *= 2;
            player1.boosted = true;
            player1.boostStartTime = SDL_GetTicks();
            speedBoost.active = false;
        }

        // Ally 1 ăn PU (PvP hoặc PvC)
        if (checkPowerUpCollision(ally1, speedBoost)) {
            if (!ally1.boosted) ally1.speed *= 2;
            ally1.boosted = true;
            ally1.boostStartTime = SDL_GetTicks();
            speedBoost.active = false;
        }

        // Player 2 ăn PU
        if (checkPowerUpCollision(player2, speedBoost)) {
            if (!player2.boosted) player2.speed *= 2;
            player2.boosted = true;
            player2.boostStartTime = SDL_GetTicks();
            speedBoost.active = false;
        }

        // Ally 2 ăn PU (chỉ PvP)
        if (gameMode == PLAYER_VS_PLAYER && checkPowerUpCollision(ally2, speedBoost)) {
            if (!ally2.boosted) ally2.speed *= 2;
            ally2.boosted = true;
            ally2.boostStartTime = SDL_GetTicks();
            speedBoost.active = false;
        }
    }
}

            }
        }

auto checkBoostReset = [](Player &p) {
    if (p.boosted && SDL_GetTicks() - p.boostStartTime > 5000) {
        p.speed /= 2;
        p.boosted = false;
        p.boostCooldown = SDL_GetTicks() + 5000;
    }
};

checkBoostReset(player1);
checkBoostReset(ally1);
checkBoostReset(player2);
checkBoostReset(ally2);


checkPlayerCollision(player1, player2);
checkPlayerCollision(player1, ally2);
checkPlayerCollision(ally1, player2);
checkPlayerCollision(ally1, ally2);
checkPlayerCollision(player1, ally1);
checkPlayerCollision(player2, ally2);


        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 255,255,255,255);
        SDL_Rect field_border = {FIELD_X-3, FIELD_Y-3, FIELD_WIDTH+6, FIELD_HEIGHT+6};
        SDL_RenderFillRect(renderer, &field_border);

        if (showGoalText && SDL_GetTicks() - goalStartTime < 2000) {
            int flash = ((SDL_GetTicks() / 200) % 2) * 80;
            SDL_SetRenderDrawColor(renderer,
                min(255, 151 + flash),
                min(255, 180 + flash),
                min(255, 145 + flash),
                255);
        }

        for (int i = 0; i < FIELD_WIDTH; i += 100) {
            SDL_Color c = (i/100 % 2 == 0) ? SDL_Color{87,163,67,255} : SDL_Color{67,143,47,255};
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
            SDL_Rect stripe = {FIELD_X + i, FIELD_Y, 100, FIELD_HEIGHT};
            SDL_RenderFillRect(renderer, &stripe);
        }

        SDL_SetRenderDrawColor(renderer, 255,255,255,255);
        SDL_RenderDrawLine(renderer, FIELD_X + FIELD_WIDTH/2, FIELD_Y, FIELD_X + FIELD_WIDTH/2, FIELD_Y + FIELD_HEIGHT);

        for (int w = -100; w <= 100; w++) {
            for (int h = -100; h <= 100; h++) {
                int r2 = w*w + h*h;
                if (r2 <= 100*100 && r2 >= 95*95) {
                    SDL_RenderDrawPoint(renderer, WINDOW_WIDTH/2 + w, WINDOW_HEIGHT/2 + h);
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 255,255,255,255);

        SDL_Rect leftBox = {FIELD_X, FIELD_Y + FIELD_HEIGHT/2 - 100, 150, 200};
        SDL_RenderDrawRect(renderer, &leftBox);

        SDL_Rect rightBox = {FIELD_X + FIELD_WIDTH - 150, FIELD_Y + FIELD_HEIGHT/2 - 100, 150, 200};
        SDL_RenderDrawRect(renderer, &rightBox);

        if (speedBoost.active) {
            SDL_SetRenderDrawColor(renderer, 255, 223, 0, 255);
            drawCircle(renderer, speedBoost.x, speedBoost.y, PLAYER_RADIUS/2);
        }

        drawPlayer(renderer, player1, ctrl1 == &player1);
        drawPlayer(renderer, ally1,   ctrl1 == &ally1);
        if (gameMode == PLAYER_VS_PLAYER) {
    drawPlayer(renderer, player2, ctrl2 == &player2);
    drawPlayer(renderer, ally2,   ctrl2 == &ally2);
} else {
    drawPlayer(renderer, player2); // AI player
}


        drawBallWithShadow(renderer, ball);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &goal1);
        SDL_RenderFillRect(renderer, &goal2);

        // --- Score rendering: create surface -> texture -> render -> cleanup
        char score_text[128];
        sprintf(score_text, "Chile : %d - %s: %d", player1Score, (gameMode == PLAYER_VS_PLAYER) ? "maroc" : "maroc(Com)", player2Score);
        SDL_Color textColor = {255, 255, 255, 255};
        SDL_Surface* scoreSurface = TTF_RenderText_Solid(font, score_text, textColor);
        if (scoreSurface) {
            SDL_Texture* scoreTex = SDL_CreateTextureFromSurface(renderer, scoreSurface);
            int text_width = scoreSurface->w;
            int text_height = scoreSurface->h;
            SDL_FreeSurface(scoreSurface);
            if (scoreTex) {
                SDL_Rect textRect = {WINDOW_WIDTH / 2 - text_width / 2, 30, text_width, text_height};
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
                SDL_Rect bgRect = {textRect.x - 10, textRect.y - 5, textRect.w + 20, textRect.h + 10};
                SDL_RenderFillRect(renderer, &bgRect);
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                SDL_RenderDrawRect(renderer, &bgRect);
                SDL_RenderCopy(renderer, scoreTex, NULL, &textRect);
                SDL_DestroyTexture(scoreTex);
            }
        }

        // Timer
        Uint32 now = SDL_GetTicks();
        Uint32 elapsed = (now - start) / 1000;
        Uint32 remaining = (gameDuration > elapsed) ? (gameDuration - elapsed) : 0;
        Uint32 minutes = remaining / 60;
        Uint32 seconds = remaining % 60;
        char buffer[20];
        sprintf(buffer, "%02d:%02d", minutes, seconds);
        string timerText = "⏱ " + string(buffer);

        SDL_Surface* timerSurface = TTF_RenderText_Solid(font, timerText.c_str(), textColor);
        if (timerSurface) {
            SDL_Texture* timerTex = SDL_CreateTextureFromSurface(renderer, timerSurface);
            SDL_FreeSurface(timerSurface);
            if (timerTex) {
                SDL_Rect Message_rect = {5, 5, 200, 30};
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
                SDL_Rect timerBg = {Message_rect.x - 5, Message_rect.y - 2, Message_rect.w + 10, Message_rect.h + 4};
                SDL_RenderFillRect(renderer, &timerBg);
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                SDL_RenderDrawRect(renderer, &timerBg);
                SDL_RenderCopy(renderer, timerTex, NULL, &Message_rect);
                SDL_DestroyTexture(timerTex);
            }
        }
if (remaining <= 0)
{
    EndResult result = showEndScreen(renderer, largefont, player1Score, player2Score, gameMode);

    if (result == END_RESTART) {
        // Reset lại game
        player1Score = player2Score = 0;
        player1.x = WINDOW_WIDTH / 4;  player1.y = WINDOW_HEIGHT / 2;
        player2.x = WINDOW_WIDTH * 3 / 4; player2.y = WINDOW_HEIGHT / 2;
        ball.x = WINDOW_WIDTH / 2; ball.y = WINDOW_HEIGHT / 2;
        ball.dx = ball.dy = 0;
        start = SDL_GetTicks();
        continue; // bắt đầu lại vòng lặp chính
    }
    else if (result == END_MENU) {
        gameMode = showMenu(renderer, font, largefont);
        player1Score = player2Score = 0;
        ball.x = WINDOW_WIDTH / 2; ball.y = WINDOW_HEIGHT / 2;
        ball.dx = ball.dy = 0;
        start = SDL_GetTicks();
        continue;
    }
    else if (result == END_QUIT) {
        isRunning = false;
    }
}


        if (showGoalText) {
            Uint32 now2 = SDL_GetTicks();
            if (now2 - goalStartTime < 2000) {
                SDL_Color goalColor = {255, 215, 0, 255};
                SDL_Surface* goalSurface = TTF_RenderText_Solid(largefont, goalMessage.c_str(), goalColor);
                if (goalSurface) {
                    SDL_Texture* goalTex = SDL_CreateTextureFromSurface(renderer, goalSurface);
                    SDL_Rect goalRect = {WINDOW_WIDTH / 2 - goalSurface->w / 2, WINDOW_HEIGHT / 2 - goalSurface->h / 2, goalSurface->w, goalSurface->h};
                    SDL_FreeSurface(goalSurface);
                    if (goalTex) {
                        SDL_RenderCopy(renderer, goalTex, NULL, &goalRect);
                        SDL_DestroyTexture(goalTex);
                    }
                }
            } else {
                showGoalText = false;
            }
        }

        SDL_RenderPresent(renderer);

        frameTime = SDL_GetTicks() - frameStart;
        if (frameDelay > frameTime) 
        {
            SDL_Delay(frameDelay - frameTime);
        }
    }

    if (font) TTF_CloseFont(font);
    if (largefont) TTF_CloseFont(largefont);
    TTF_Quit();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();
    return 0;
}
