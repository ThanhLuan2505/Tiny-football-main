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



struct Player
{
    int x, y;
    float dx, dy;
    float speed;
    SDL_Color color;
    bool boosted;             // Cờ kiểm tra xem đã kích hoạt tăng tốc chưa
    bool timestop ;             // kiem tra co dung bot lai chua
    Uint32 boostStartTime;     // Thời gian bắt đầu tăng tốc
    Uint32 stopStartTime;
    Uint32 boostCooldown; // thời gian chờ sau khi boost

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

void movePlayer1(Player &player, Player &otherPlayer, const Uint8 *keys) 
{
    int newX = player.x;
    int newY = player.y;

    // Kiểm tra nếu phím X được nhấn để tăng tốc
    if (keys[SDL_SCANCODE_X] && !player.boosted && SDL_GetTicks() > player.boostCooldown) 
    {
        player.speed *= 2;
        player.boosted = true;
        player.boostStartTime = SDL_GetTicks();
    }


    // Nếu đã tăng tốc, kiểm tra xem thời gian tăng tốc có vượt quá 5 giây không
    if (player.boosted && SDL_GetTicks() - player.boostStartTime > 5000) 
    {
        player.speed /= 2;
        player.boosted = false;
        player.boostCooldown = SDL_GetTicks() + 5000; // chờ 5 giây mới được boost lại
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

    // Kiểm tra nếu phím X được nhấn để tăng tốc
    if (keys[SDL_SCANCODE_RSHIFT] && !player.boosted && SDL_GetTicks() > player.boostCooldown) 
    {
        player.speed *= 2;
        player.boosted = true;
        player.boostStartTime = SDL_GetTicks();
    }


    // Nếu đã tăng tốc, kiểm tra xem thời gian tăng tốc có vượt quá 5 giây không
    if (player.boosted && SDL_GetTicks() - player.boostStartTime > 5000) 
    {
        player.speed /= 2;
        player.boosted = false;
        player.boostCooldown = SDL_GetTicks() + 5000; // chờ 5 giây mới được boost lại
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

        // Alpha từ 0 → 255 theo thời gian
        int alpha = (int)(255.0f * elapsed / duration);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, alpha);
        SDL_RenderFillRect(renderer, NULL);
        SDL_RenderPresent(renderer);

        SDL_Delay(16); // ~60fps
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
        computer.stopStartTime = SDL_GetTicks();  // Ghi lại thời gian bắt đầu tăng tốc
        // Nếu đã tăng tốc, kiểm tra xem thời gian tăng tốc có vượt quá 10 giây không
    }
    if (computer.timestop &&  SDL_GetTicks() - computer.stopStartTime  > 2000 ) 
    {
        computer.speed *= 100;  // Trả về tốc độ bình thường
        computer.timestop = false;  // Đánh dấu đã sử dụng tăng tốc xong
    }

    // Nếu bóng gần AI (tức là AI đang có bóng)
    if (checkCollision(computer, ball))
    {
        // Di chuyển về hướng khung thành đối phương (goal1 nếu AI là player2, goal2 nếu AI là player1)
        dx = goal1.x - ball.x;
        dy = (goal1.y + goal1.h / 2) - ball.y;  // Hướng đến giữa khung thành

        distance = sqrt(dx * dx + dy * dy);

        // Chuyển hướng bóng về khung thành
        if (distance > 0) {
            dx /= distance;
            dy /= distance;
        }

        //Di chuyển bóng theo hướng đã tính toán
        ball.dx = dx * ball.speed;
        ball.dy = dy * ball.speed;

        // ball.x += ball.dx;
        // ball.y += ball.dy;
    }
    else
    {
        if((computer.x-goal1.x) < (ball.x-goal1.x+PLAYER_RADIUS*2) ){
            dx = ball.x - computer.x+PLAYER_RADIUS*2;
            distance = sqrt(dx * dx);
             if (distance > 0) {
               dx /= distance;
            }

            // Cập nhật vị trí của AI di chuyển theo hướng bóng
            int newX = computer.x + dx * computer.speed;
            //int newY = computer.y + dy * computer.speed;

            // Đảm bảo AI không vượt quá giới hạn sân bóng
            newX = max(FIELD_X + PLAYER_RADIUS, min(newX, FIELD_X + FIELD_WIDTH - PLAYER_RADIUS));
            //newY = max(FIELD_Y + PLAYER_RADIUS, min(newY, FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS));

            computer.x = newX;
            // computer.y = newY;

        }
        else if((computer.x-goal1.x) == (ball.x-goal1.x+PLAYER_RADIUS*2)){
            int gg = (ball.y-goal1.y);
            int zz = (ball.x-goal1.x);
            int tt = sqrt(gg * gg + zz * zz) ;
            gg = gg/tt ;

            dy = ball.y-computer.y + gg*PLAYER_RADIUS*2 ;
            
            distance = sqrt(dy * dy);
            if (distance > 0) {
            dy /= distance;
            }

            // Cập nhật vị trí của AI di chuyển theo hướng bóng
            // int newX = computer.x + dx * computer.speed;
            int newY = computer.y + dy * computer.speed;

            // Đảm bảo AI không vượt quá giới hạn sân bóng
            // newX = max(FIELD_X + PLAYER_RADIUS, min(newX, FIELD_X + FIELD_WIDTH - PLAYER_RADIUS));
            newY = max(FIELD_Y + PLAYER_RADIUS, min(newY, FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS));

            // computer.x = newX;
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

        // Cập nhật vị trí của AI di chuyển theo hướng bóng
        int newX = computer.x + dx * computer.speed;
        int newY = computer.y + dy * computer.speed;

        // Đảm bảo AI không vượt quá giới hạn sân bóng
        newX = max(FIELD_X + PLAYER_RADIUS, min(newX, FIELD_X + FIELD_WIDTH - PLAYER_RADIUS));
        newY = max(FIELD_Y + PLAYER_RADIUS, min(newY, FIELD_Y + FIELD_HEIGHT - PLAYER_RADIUS));

        computer.x = newX;
        computer.y = newY;
        }      
    } 
}



void drawPlayer(SDL_Renderer *renderer, Player &player)
{
    // Nếu đang boost → vẽ viền vàng
    if (player.boosted) {
        SDL_SetRenderDrawColor(renderer, 255, 215, 0, 200); // vàng gold
        drawCircle(renderer, player.x, player.y, PLAYER_RADIUS + 6);
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    drawCircle(renderer, player.x, player.y, PLAYER_RADIUS + 3);

    SDL_SetRenderDrawColor(renderer, player.color.r, player.color.g, player.color.b, player.color.a);
    drawCircle(renderer, player.x, player.y, PLAYER_RADIUS);
}


// ================= Thêm hiệu ứng bóng đổ =================
void drawBallWithShadow(SDL_Renderer *renderer, Player &ball) {
    // Đổ bóng dưới chân bóng
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 100);
    drawCircle(renderer, ball.x + 3, ball.y + 3, PLAYER_RADIUS);

    // Nếu bóng đang di chuyển nhanh -> vẽ bóng mờ phía sau (motion trail)
    if (abs(ball.dx) + abs(ball.dy) > 5) {
        SDL_SetRenderDrawColor(renderer, 200, 200, 200, 100);
        drawCircle(renderer, ball.x - ball.dx * 2, ball.y - ball.dy * 2, PLAYER_RADIUS);
    }

    // Bóng nền trắng
    SDL_SetRenderDrawColor(renderer, 240, 240, 240, 255);
    drawCircle(renderer, ball.x, ball.y, PLAYER_RADIUS);

    // Viền đen quanh bóng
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

    // Họa tiết đen đơn giản trên mặt bóng
    SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
    drawCircle(renderer, ball.x, ball.y, PLAYER_RADIUS/3); // tâm bóng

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

void showEndScreen(SDL_Renderer* renderer, TTF_Font* fontLarge,
                   int player1Score, int player2Score, GameMode gameMode) {
    bool endRunning = true;
    SDL_Event event;
    std::string message;

    if (player1Score > player2Score) message = "Player 1 Wins!";
    else if (player2Score > player1Score) {
        message = (gameMode == PLAYER_VS_PLAYER) ? "Player 2 Wins!" : "Computer Wins!";
    } else message = "It's a Draw!";

    while (endRunning) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) endRunning = false;
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_q) endRunning = false;
                // bạn có thể thêm: R = replay, M = back to menu
            }
        }

        // Nền màu
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
        SDL_RenderClear(renderer);

        // Hiển thị kết quả
        SDL_Color textColor = {255, 255, 0, 255};
        SDL_Surface* surface = TTF_RenderText_Solid(fontLarge, message.c_str(), textColor);
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_Rect rect = {WINDOW_WIDTH/2 - surface->w/2, WINDOW_HEIGHT/2 - surface->h/2,
                         surface->w, surface->h};
        SDL_FreeSurface(surface);
        SDL_RenderCopy(renderer, tex, NULL, &rect);
        SDL_DestroyTexture(tex);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
}


GameMode showMenu(SDL_Renderer *renderer, TTF_Font *font, TTF_Font *fontLarge)
{
    SDL_Event event;
    bool quit = false;
    int selected = 0;
    bool showInstructions = false; // Biến kiểm tra xem có hiển thị hướng dẫn hay không

    while (!quit)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                return PLAYER_VS_PLAYER;  // Exit game
            }
            else if (event.type == SDL_KEYDOWN)
            {
                switch (event.key.keysym.sym)
                {
                    case SDLK_UP:
                        selected = (selected - 1 + 3) % 3; // Có 3 lựa chọn: Player vs Player, Player vs Computer, Instruction
                        break;
                    case SDLK_DOWN:
                        selected = (selected + 1) % 3;
                        break;
                    case SDLK_RETURN:
                        if (selected == 2)
                        {
                            showInstructions = !showInstructions; // Bật/tắt hướng dẫn
                        }
                        else
                        {
                            quit = true;
                            fadeOut(renderer, 1000); // 1000ms = 1 giây
                        }
                        break;
                }
            }
        }

        // Xóa màn hình
        SDL_SetRenderDrawColor(renderer, 113, 139, 91, 255); // Màu nền xanh lá
        SDL_RenderClear(renderer);

        // Màu văn bản
        SDL_Color textColor = {255, 255, 255, 255};
        SDL_Color selectedColor = {255, 255, 0, 255};

        // Khung tên trò chơi (font lớn hơn)
        SDL_Surface* titleSurface = TTF_RenderText_Solid(fontLarge, "KIM RI CHA - MOHAMMED SATIJ League", textColor);
        SDL_Texture* titleTexture = SDL_CreateTextureFromSurface(renderer, titleSurface);

        SDL_Rect titleRect = {WINDOW_WIDTH / 2 - titleSurface->w / 2, 100, titleSurface->w, titleSurface->h};
        SDL_RenderCopy(renderer, titleTexture, NULL, &titleRect);

        SDL_FreeSurface(titleSurface);
        SDL_DestroyTexture(titleTexture);

        // Menu các chế độ chơi
        SDL_Surface* text1 = nullptr;
        if (selected == 0) {
            text1 = TTF_RenderText_Solid(fontLarge, "Player vs Player", selectedColor);
        } else {
            text1 = TTF_RenderText_Solid(font, "Player vs Player", textColor);
}

        SDL_Surface* text2 = nullptr;
        if (selected == 1) {
            text2 = TTF_RenderText_Solid(fontLarge, "Player vs Computer", selectedColor);
        } else {
            text2 = TTF_RenderText_Solid(font, "Player vs Computer", textColor);
        }

        SDL_Surface* instructionText = nullptr;
        if (selected == 2) {
            instructionText = TTF_RenderText_Solid(fontLarge, "Instruction", selectedColor);
        } else {
            instructionText = TTF_RenderText_Solid(font, "Instruction", textColor);
        }



        SDL_Texture* text1Texture = SDL_CreateTextureFromSurface(renderer, text1);
        SDL_Texture* text2Texture = SDL_CreateTextureFromSurface(renderer, text2);
        SDL_Texture* instructionTexture = SDL_CreateTextureFromSurface(renderer, instructionText);

        SDL_Rect text1Rect = {WINDOW_WIDTH / 2 - text1->w / 2, WINDOW_HEIGHT / 2 - 50, text1->w, text1->h};
        SDL_Rect text2Rect = {WINDOW_WIDTH / 2 - text2->w / 2, WINDOW_HEIGHT / 2 + 50, text2->w, text2->h};
        SDL_Rect instructionRect = {WINDOW_WIDTH / 2 - instructionText->w / 2, WINDOW_HEIGHT / 2 + 150, instructionText->w, instructionText->h};

        SDL_RenderCopy(renderer, text1Texture, NULL, &text1Rect);
        SDL_RenderCopy(renderer, text2Texture, NULL, &text2Rect);
        SDL_RenderCopy(renderer, instructionTexture, NULL, &instructionRect);

        SDL_FreeSurface(text1);
        SDL_FreeSurface(text2);
        SDL_FreeSurface(instructionText);
        SDL_DestroyTexture(text1Texture);
        SDL_DestroyTexture(text2Texture);
        SDL_DestroyTexture(instructionTexture);

        // Kiểm tra xem có hiển thị hướng dẫn hay không
        if (showInstructions)
        {
            SDL_Surface* instructionSurface = TTF_RenderText_Solid(font, "Use WASD to move, X to boost speed, Z to deflect the ball, C to freeze the computer", textColor);
            SDL_Texture* instructionTexture = SDL_CreateTextureFromSurface(renderer, instructionSurface);

            SDL_Rect instructionDisplayRect = {WINDOW_WIDTH / 2 - instructionSurface->w / 2, WINDOW_HEIGHT / 2 + 250, instructionSurface->w, instructionSurface->h};
            SDL_RenderCopy(renderer, instructionTexture, NULL, &instructionDisplayRect);

            SDL_FreeSurface(instructionSurface);
            SDL_DestroyTexture(instructionTexture);
        }

        // Hiển thị mọi thứ
        SDL_RenderPresent(renderer);
    }

    return (selected == 0) ? PLAYER_VS_PLAYER : PLAYER_VS_COMPUTER;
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
    // Khởi tạo window
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *window = SDL_CreateWindow("Tiny Football", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);


    Player player1 = {WINDOW_WIDTH / 4, WINDOW_HEIGHT / 2, 0, 0, 4, {220,20,60,255}, false, false, 0, 0, 0};  // đỏ tươi
    Player player2 = {WINDOW_WIDTH * 3 / 4, WINDOW_HEIGHT / 2, 0, 0, 4, {30,144,255,255}, false, false, 0, 0, 0}; // xanh dương đậm




    Player ball = {WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, 0, 0, 2, {255, 255, 255, 255}};

    PowerUp speedBoost = {0, 0, false, 0, 8000}; // tồn tại 8 giây nếu không ai ăn
    Uint32 lastSpawn = 0;

    // Khởi tạo SDL_ttf
    if (TTF_Init() == -1) 
    {
        cout << "TTF_Init: " << TTF_GetError() << endl;
        exit(2);
    }

    // Load font
    TTF_Font* font = TTF_OpenFont("./font/AldotheApache.ttf", 24);
    if (font == NULL) 
    {
        cout << "TTF_OpenFont: " << TTF_GetError() << endl;
    }
    TTF_Font* largefont = TTF_OpenFont("./font/AldotheApache.ttf", 48);
    if (font == NULL) 
    {
        cout << "TTF_OpenFont: " << TTF_GetError() << endl;
    }

    GameMode gameMode = showMenu(renderer, font, largefont);

    bool isRunning = true,  paused = false;
    int player2Score =0, player1Score = 0;
    // ================= Thêm biến hiệu ứng ghi bàn =================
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
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) paused = !paused;
        }

        if (paused) {
            SDL_Color textColor = {255,255,255,255};
            SDL_Surface* pauseSurface = TTF_RenderText_Solid(font, "PAUSED - ESC=Resume, Q=Quit", textColor);
            SDL_Texture* pauseTex = SDL_CreateTextureFromSurface(renderer, pauseSurface);
            SDL_FreeSurface(pauseSurface);
            SDL_Rect pauseRect = {WINDOW_WIDTH/2 - 200, WINDOW_HEIGHT/2 - 30, 400, 60};
            SDL_RenderCopy(renderer, pauseTex, NULL, &pauseRect);
            SDL_DestroyTexture(pauseTex);
            SDL_RenderPresent(renderer);

            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            if (keys[SDL_SCANCODE_Q]) isRunning = false;
            SDL_Delay(100);
            continue;
        }

        const Uint8 *keys = SDL_GetKeyboardState(NULL);
        movePlayer1(player1, player2, keys);
        if (gameMode == PLAYER_VS_PLAYER) {
            movePlayer2(player2, player1, keys);
        } else {
            moveComputer(player2, ball, keys);
        }
        moveBall(ball);

        if (checkCollision(player1, ball)) 
        {
            int dx = ball.x - player1.x;
            int dy = ball.y - player1.y;
            int distance = sqrt(dx*dx + dy*dy);

            // Normalize the direction vector (dx, dy) and scale it by the ball's speed
            ball.dx = ball.speed * dx / distance;
            ball.dy = ball.speed * dy / distance;
        }
        if (checkCollision(player2, ball)) 
        {
            int dx = ball.x - player2.x;
            int dy = ball.y - player2.y;
            int distance = sqrt(dx*dx + dy*dy);

            // Normalize the direction vector (dx, dy) and scale it by the ball's speed
            ball.dx = ball.speed * dx / distance;
            ball.dy = ball.speed * dy / distance;
        }

        if (checkGoal(goal1, ball)) 
        {
            player2Score++;
            showGoalText = true;
            goalStartTime = SDL_GetTicks();
            goalMessage = "GOAL! Player 2";
            // Thiết lập lại bóng
            ball.x = WINDOW_WIDTH / 2;
            ball.y = WINDOW_HEIGHT / 2;
            ball.dx = 0;
            ball.dy = 0;
            // Thiết lập vị trí người chơi
            player1.x = WINDOW_WIDTH / 4;
            player1.y = WINDOW_HEIGHT / 2;
            player2.x = WINDOW_WIDTH * 3 / 4;
            player2.y = WINDOW_HEIGHT / 2;
        }
        if (checkGoal(goal2, ball)) 
        {
            player1Score++;
            // Thêm hiệu ứng GOAL!
            showGoalText = true;
            goalStartTime = SDL_GetTicks();
            goalMessage = "GOAL! Player 1";
            // Thiết lập lại bóng
            ball.x = WINDOW_WIDTH / 2;
            ball.y = WINDOW_HEIGHT / 2;
            ball.dx = 0;
            ball.dy = 0;
            // Thiết lập vị trí người chơi
            player1.x = WINDOW_WIDTH / 4;
            player1.y = WINDOW_HEIGHT / 2;
            player2.x = WINDOW_WIDTH * 3 / 4;
            player2.y = WINDOW_HEIGHT / 2;
        }

        // Spawn power-up mỗi 10 giây nếu chưa có
        if (!speedBoost.active && SDL_GetTicks() - lastSpawn > 10000) {
            spawnPowerUp(speedBoost);
            lastSpawn = SDL_GetTicks();
        }

        // Nếu có power-up trên sân
        if (speedBoost.active) {
            // Nếu hết hạn thì biến mất
            if (SDL_GetTicks() - speedBoost.spawnTime > speedBoost.duration) {
                speedBoost.active = false;
            } else {
                // Kiểm tra player ăn
                if (checkPowerUpCollision(player1, speedBoost)) {
                    if (!player1.boosted) {
                        player1.speed *= 2;
                    }
                    player1.boosted = true;
                    player1.boostStartTime = SDL_GetTicks();  // reset lại thời gian
                    speedBoost.active = false;
                }

                if (checkPowerUpCollision(player2, speedBoost)) {
                    if (!player2.boosted) {
                        player2.speed *= 2;
                    }
                    player2.boosted = true;
                    player2.boostStartTime = SDL_GetTicks();  // reset lại thời gian
                    speedBoost.active = false;
                }
            }
        }
    
        SDL_RenderClear(renderer);

        // Vẽ sân bóng
        SDL_SetRenderDrawColor(renderer, 255,255,255,255);
        SDL_Rect field_border = {FIELD_X-3, FIELD_Y-3, FIELD_WIDTH+6, FIELD_HEIGHT+6};
        SDL_RenderFillRect(renderer, &field_border);
    // Nếu đang có hiệu ứng GOAL, cho nền nhấp nháy
    if (showGoalText && SDL_GetTicks() - goalStartTime < 2000) {
        int flash = ((SDL_GetTicks() / 200) % 2) * 80; // đổi màu 5 lần/giây
        SDL_SetRenderDrawColor(renderer,
            min(255, 151 + flash),
            min(255, 180 + flash),
            min(255, 145 + flash),
            255);
    // } else {
    //     SDL_SetRenderDrawColor(renderer, 151,180,145,255);
    }

    // SDL_Rect field = {FIELD_X, FIELD_Y, FIELD_WIDTH, FIELD_HEIGHT};
    // SDL_RenderFillRect(renderer, &field);
// Vẽ sân với 2 màu xanh xen kẽ (giống sân thật)
for (int i = 0; i < FIELD_WIDTH; i += 100) {
    SDL_Color c = (i/100 % 2 == 0) ? SDL_Color{87,163,67,255} : SDL_Color{67,143,47,255};
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    SDL_Rect stripe = {FIELD_X + i, FIELD_Y, 100, FIELD_HEIGHT};
    SDL_RenderFillRect(renderer, &stripe);
}

        // đường giữa sân
        SDL_SetRenderDrawColor(renderer, 255,255,255,255);
        SDL_RenderDrawLine(renderer, FIELD_X + FIELD_WIDTH/2, FIELD_Y, FIELD_X + FIELD_WIDTH/2, FIELD_Y + FIELD_HEIGHT);
        // vòng tròn giữa sân
        for (int w = -100; w <= 100; w++) {
            for (int h = -100; h <= 100; h++) {
                int r2 = w*w + h*h;
                if (r2 <= 100*100 && r2 >= 95*95) {
                    SDL_RenderDrawPoint(renderer, WINDOW_WIDTH/2 + w, WINDOW_HEIGHT/2 + h);
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 255,255,255,255);

        // penalty box bên trái
        SDL_Rect leftBox = {FIELD_X, FIELD_Y + FIELD_HEIGHT/2 - 100, 150, 200};
        SDL_RenderDrawRect(renderer, &leftBox);

        // penalty box bên phải
        SDL_Rect rightBox = {FIELD_X + FIELD_WIDTH - 150, FIELD_Y + FIELD_HEIGHT/2 - 100, 150, 200};
        SDL_RenderDrawRect(renderer, &rightBox);

        if (speedBoost.active) {
        SDL_SetRenderDrawColor(renderer, 255, 223, 0, 255); // vàng
        drawCircle(renderer, speedBoost.x, speedBoost.y, PLAYER_RADIUS/2);
}



        //vẽ player và ball
        drawPlayer(renderer, player1);
        drawPlayer(renderer, player2);
        drawBallWithShadow(renderer, ball);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &goal1);
        SDL_RenderFillRect(renderer, &goal2);

        // Màu background
        SDL_SetRenderDrawColor(renderer, 113,139,91,255);

        // Create a string with the scores
        char score_text[50];
        sprintf(score_text, "Chile : %d - %s: %d", player1Score, (gameMode == PLAYER_VS_PLAYER) ? "maroc" : "maroc(Com)", player2Score);


        // Render the text to a surface
        SDL_Color textColor = {255, 255, 255, 255};
        SDL_Surface* textSurface = TTF_RenderText_Solid(font, score_text, textColor);

        SDL_Texture* text = SDL_CreateTextureFromSurface(renderer, textSurface);
        int text_width = textSurface->w;
        int text_height = textSurface->h;
        SDL_FreeSurface(textSurface);

// Vị trí bảng điểm
SDL_Rect textRect = {WINDOW_WIDTH / 2 - text_width / 2, 30, text_width, text_height};

// Nền đen mờ
SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
SDL_Rect bgRect = {textRect.x - 10, textRect.y - 5, textRect.w + 20, textRect.h + 10};
SDL_RenderFillRect(renderer, &bgRect);

// Viền trắng
SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
SDL_RenderDrawRect(renderer, &bgRect);

// Chữ trắng
textColor = {255, 255, 255, 255};
textSurface = TTF_RenderText_Solid(font, score_text, textColor);
// SDL_Texture* text = SDL_CreateTextureFromSurface(renderer, textSurface);
SDL_FreeSurface(textSurface);

// Vẽ chữ đè lên nền
SDL_RenderCopy(renderer, text, NULL, &textRect);
SDL_DestroyTexture(text);




        // Render the text
        SDL_RenderCopy(renderer, text, NULL, &textRect);

        // Get the current time
        Uint32 now = SDL_GetTicks();

        // Calculate the elapsed time in seconds
        Uint32 elapsed = (now - start) / 1000;

        // Thời gian còn lại
        Uint32 remaining = (gameDuration > elapsed) ? (gameDuration - elapsed) : 0;

        // Chuyển thành phút:giây
        Uint32 minutes = remaining / 60;
        Uint32 seconds = remaining % 60;

        char buffer[20];
        sprintf(buffer, "%02d:%02d", minutes, seconds);

        string timerText = "⏱ " + string(buffer);


        // Render the timer text
        SDL_Surface* surfaceMessage = TTF_RenderText_Solid(font, timerText.c_str(), textColor);
        SDL_Texture* Message = SDL_CreateTextureFromSurface(renderer, surfaceMessage);

        SDL_Rect Message_rect; //create a rect
        Message_rect.x = 5;  //controls the rect's x coordinate 
        Message_rect.y = 5; // controls the rect's y coordinte
        Message_rect.w = 200; // controls the width of the rect
        Message_rect.h = 30; // controls the height of the rect

        // Nền đen mờ cho timer
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
        SDL_Rect timerBg = {Message_rect.x - 5, Message_rect.y - 2, Message_rect.w + 10, Message_rect.h + 4};
        SDL_RenderFillRect(renderer, &timerBg);

        // Viền trắng
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, &timerBg);

        // Render chữ timer (vàng gold cho nổi)
        SDL_Color timerColor = {255, 215, 0, 255};
        SDL_FreeSurface(surfaceMessage); // free cũ trước khi vẽ lại
        surfaceMessage = TTF_RenderText_Solid(font, timerText.c_str(), timerColor);
        Message = SDL_CreateTextureFromSurface(renderer, surfaceMessage);
        SDL_RenderCopy(renderer, Message, NULL, &Message_rect);

        // Render the message to the window
        SDL_RenderCopy(renderer, Message, NULL, &Message_rect);

        SDL_FreeSurface(surfaceMessage);

        if (remaining <= 0)
        {
            isRunning = false;
            // Determine the winner
            string message;
            if (player1Score > player2Score)
            {
                message = "Player 1 wins!";
            }
            else if (player2Score > player1Score)
            {
                message = (gameMode == PLAYER_VS_PLAYER) ? "Player 2 wins!" : "Computer wins!";
            }
            else
            {
                message = "It's a draw!";
            }

            // Hiển thị kết quả
            showEndScreen(renderer, largefont, player1Score, player2Score, gameMode);

        
        }

        // ================= Hiển thị hiệu ứng GOAL! =================
        if (showGoalText) {
            Uint32 now = SDL_GetTicks();
            if (now - goalStartTime < 2000) { // hiển thị 2 giây
                SDL_Color goalColor = {255, 215, 0, 255}; // vàng gold
                SDL_Surface* goalSurface = TTF_RenderText_Solid(largefont, goalMessage.c_str(), goalColor);
                SDL_Texture* goalTex = SDL_CreateTextureFromSurface(renderer, goalSurface);

                SDL_Rect goalRect = {
                    WINDOW_WIDTH / 2 - goalSurface->w / 2,
                    WINDOW_HEIGHT / 2 - goalSurface->h / 2,
                    goalSurface->w, goalSurface->h
                };

                SDL_RenderCopy(renderer, goalTex, NULL, &goalRect);

                SDL_FreeSurface(goalSurface);
                SDL_DestroyTexture(goalTex);
            } else {
                showGoalText = false; // tắt sau 2 giây
            }
        }

        
        SDL_RenderPresent(renderer);

        // Don't forget to destroy the texture
        SDL_DestroyTexture(text);
        SDL_DestroyTexture(Message);

        //chỉnh frametime
        frameTime = SDL_GetTicks() - frameStart;

        if (frameDelay > frameTime) 
        {
            SDL_Delay(frameDelay - frameTime);
        }
    }

    TTF_CloseFont(font);
    TTF_Quit();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}