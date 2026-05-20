#include<stdio.h>
#include<time.h>
#include<windows.h>
#include<stdlib.h>
#include<string.h>
#include<stdbool.h>
#include<conio.h>

// 额外颜色常量定义（windows.h可能未定义）
#ifndef FOREGROUND_YELLOW
#define FOREGROUND_YELLOW    (FOREGROUND_RED | FOREGROUND_GREEN)
#endif
#ifndef FOREGROUND_CYAN
#define FOREGROUND_CYAN      (FOREGROUND_BLUE | FOREGROUND_GREEN)
#endif

#define U 1
#define D 2
#define L 3
#define R 4

#define USER_FILE "user.txt"
#define LOG_FILE  "log.txt"

#define MAP_WIDTH  56
#define MAP_HEIGHT 24
#define GAME_AREA_X 0
#define GAME_AREA_Y 2

typedef struct SNAKE
{
    int x;
    int y;
    struct SNAKE* next;
} snake;

typedef struct {
    int userId;
    char username[50];
    char password[50];
    int totalScore;
    int totalGames;
    time_t registerTime;
} User;

typedef struct {
    int logId;
    int userId;
    char username[50];
    int score;
    int snakeLength;
    time_t playTime;
    int survivalTime;
} GameLog;

int score = 0, add = 10;
int status, sleeptime = 200;
snake* head, * food;
snake* q;
int endgamestatus = 0;
int showLogRight = 0;
int survivalTime = 0;
char currentUser[20] = {0};
time_t gameStartTime;
int userId = 0;
int gamePaused = 0;
int gameSpeedLevel = 1;

void Pos(int x, int y);
void creatMap();
void initsnake();
int biteself();
void createfood();
void cantcrosswall();
void snakemove();
void pause();
void gamecircle();
void welcometogame();
void endgame();
void gamestart();
bool isUserRegistered();
void userRegister();
bool userLogin();
int generateUserId(const char* username);
void recordGameLog();
void showGameLogOnRight();
void drawUIFrame();
void drawInfoPanel();
void setConsoleColor(int color);
void gotoxy(int x, int y);
void drawLoadingBar();
void showMainMenu();
void showHelp();
void updateScore(int points);
void drawSnakeBody();
void clearSnakeTail(snake* tail);
char* getCurrentTimeString();
void initGameData();
void freeSnakeList();

void Pos(int x, int y)
{
    COORD pos;
    HANDLE hOutput;
    pos.X = x;
    pos.Y = y;
    hOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleCursorPosition(hOutput, pos);
}

void setConsoleColor(int color)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

void gotoxy(int x, int y)
{
    COORD pos = {x, y};
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}

void drawLoadingBar()
{
    system("cls");
    Pos(40, 12);
    printf("正在加载贪吃蛇游戏...");
    Pos(30, 14);
    printf("╔");
    for(int i = 0; i < 40; i++) printf("═");
    printf("╗\n");
    Pos(30, 15);
    printf("║");
    Pos(70, 15);

    for(int i = 0; i < 40; i++)
    {
        printf("█");
        Sleep(20);
    }
    printf("║");
    Pos(30, 16);
    printf("╚");
    for(int i = 0; i < 40; i++) printf("═");
    printf("╝");
    Sleep(500);
    system("cls");
}

bool isUserRegistered() {
    FILE* fp = fopen(USER_FILE, "r");
    if (fp == NULL) return false;
    fclose(fp);
    return true;
}

void userRegister() {
    char username[20] = {0};
    char password[20] = {0};
    FILE* fp = fopen(USER_FILE, "w");
    if (fp == NULL) {
        Pos(20, 15);
        setConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
        printf("文件打开失败！\n");
        setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        exit(1);
    }

    system("cls");
    drawUIFrame();
    Pos(35, 10);
    setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    printf("┌─────────────────────────────┐");
    Pos(35, 11);
    printf("│       首次使用 - 注册账号      │");
    Pos(35, 12);
    printf("└─────────────────────────────┘");

    Pos(35, 14);
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    printf("请输入用户名：");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    scanf("%s", username);

    Pos(35, 15);
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    printf("请输入密码：");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    scanf("%s", password);

    fprintf(fp, "%s %s\n", username, password);
    fclose(fp);

    Pos(35, 17);
    setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    printf("注册成功！按任意键继续...");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    getch();
    system("cls");
}

bool userLogin() {
    char username[20] = {0};
    char password[20] = {0};
    char fileUser[20] = {0};
    char filePwd[20] = {0};
    FILE* fp = fopen(USER_FILE, "r");
    if (fp == NULL) return false;

    drawUIFrame();
    Pos(35, 10);
    setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    printf("┌─────────────────────────────┐");
    Pos(35, 11);
    printf("│       贪吃蛇游戏登录          │");
    Pos(35, 12);
    printf("└─────────────────────────────┘");

    Pos(35, 14);
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    printf("请输入用户名：");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    scanf("%s", username);

    Pos(35, 15);
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    printf("请输入密码：");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    scanf("%s", password);

    fscanf(fp, "%s %s", fileUser, filePwd);
    fclose(fp);

    if (strcmp(username, fileUser) == 0 && strcmp(password, filePwd) == 0) {
        strcpy(currentUser, username);
        userId = generateUserId(username);
        Pos(35, 17);
        setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        printf("登录成功！%d秒后开始游戏...", 3);
        setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        Sleep(3000);
        system("cls");
        return true;
    } else {
        Pos(35, 17);
        setConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
        printf("用户名或密码错误！按任意键返回...");
        setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        getch();
        system("cls");
        return false;
    }
}

int generateUserId(const char* username) {
    int i = 0;
    int id = 0;
    for (i = 0; username[i] != '\0'; i++) {
        id += username[i];
    }
    return id % 10000;
}

char* getCurrentTimeString() {
    static char timeStr[128];
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", tm_info);
    return timeStr;
}

void recordGameLog() {
    time_t endTime = time(NULL);
    survivalTime = (int)(endTime - gameStartTime);
    FILE* fp = fopen(LOG_FILE, "a");
    if (fp == NULL) {
        printf("日志记录失败！\n");
        return;
    }

    int snakeLen = 0;
    snake* temp = head;
    while(temp != NULL) {
        snakeLen++;
        temp = temp->next;
    }

    fprintf(fp, "%d %s %d %d %d %s\n",
            userId,
            currentUser,
            score,
            snakeLen,
            survivalTime,
            getCurrentTimeString());
    fclose(fp);
}

void showGameLogOnRight() {
    for (int i = 0; i < 30; i++) {
        Pos(64, i);
        printf("                                                  ");
    }

    Pos(65, 0);
    setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    printf("╔══════════════════════╗");
    Pos(65, 1);
    printf("║     游戏历史记录     ║");
    Pos(65, 2);
    printf("╠══════════════════════╣");
    Pos(65, 3);
    printf("║ ID   用户   分数 时长 ║");
    Pos(65, 4);
    printf("╠══════════════════════╣");

    FILE* fp = fopen(LOG_FILE, "r");
    int y = 5;
    if (fp == NULL) {
        Pos(65, y);
        printf("║ 暂无游戏记录  ║");
        y++;
    } else {
        char line[256];
        while (fgets(line, sizeof(line), fp) != NULL && y < 25) {
            int uid, scr, sLen, sTime;
            char uname[50], timeStr[128];
            sscanf(line, "%d %s %d %d %d %[^\n]",
                   &uid, uname, &scr, &sLen, &sTime, timeStr);

            Pos(65, y);
            printf("║ %-4d %-6s %4d %3ds ║",
                   uid, uname, scr, sTime);
            y++;
        }
        fclose(fp);
    }

    Pos(65, y);
    printf("╚══════════════════════╝");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void drawUIFrame()
{
    setConsoleColor(FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    Pos(0, 0);
    printf("╔");
    for(int i = 0; i < 78; i++) printf("═");
    printf("╗");
    for(int i = 1; i < 29; i++) {
        Pos(0, i);
        printf("║");
        Pos(78, i);
        printf("║");
    }
    Pos(0, 29);
    printf("╚");
    for(int i = 0; i < 78; i++) printf("═");
    printf("╝");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void drawInfoPanel()
{
    setConsoleColor(FOREGROUND_CYAN | FOREGROUND_INTENSITY);
    Pos(62, 0);
    printf("【控制说明】");
    Pos(62, 1);
    printf("↑↓←→ 移动");
    Pos(62, 2);
    printf("SPACE 暂停");
    Pos(62, 3);
    printf("ESC   退出");
    Pos(62, 4);
    printf("F1    加速");
    Pos(62, 5);
    printf("F2    减速");
    Pos(62, 6);
    printf("F5    显示日志");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void initGameData()
{
    score = 0;
    add = 10;
    sleeptime = 200;
    status = R;
    endgamestatus = 0;
    survivalTime = 0;
    gamePaused = 0;
    gameSpeedLevel = 1;
    gameStartTime = time(NULL);
}

void freeSnakeList()
{
    snake* current = head;
    while(current != NULL) {
        snake* next = current->next;
        free(current);
        current = next;
    }
    head = NULL;
    if(food != NULL) {
        free(food);
        food = NULL;
    }
}

void creatMap()
{
    int i = 0;
    setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    Pos(0, 0);
    printf("╔══════════════════════════════════════════════════════════════╗");
    printf("║           贪吃蛇游戏 - 玩家: %s  ║ 得分: %d  ║ 速度: %d  ║",
           currentUser, score, gameSpeedLevel);
    printf("╚══════════════════════════════════════════════════════════════╝");

    for (i = 0; i < MAP_WIDTH; i += 2)
    {
        Pos(GAME_AREA_X + i, GAME_AREA_Y);
        printf("█");
        Pos(GAME_AREA_X + i, GAME_AREA_Y + MAP_HEIGHT);
        printf("█");
    }
    for (i = GAME_AREA_Y + 1; i < GAME_AREA_Y + MAP_HEIGHT; i++)
    {
        Pos(GAME_AREA_X, i);
        printf("█");
        Pos(GAME_AREA_X + MAP_WIDTH - 2, i);
        printf("█");
    }

    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    drawInfoPanel();
}

void initsnake()
{
    snake* tail;
    int i;
    tail = (snake*)malloc(sizeof(snake));
    tail->x = 24;
    tail->y = 12;
    tail->next = NULL;
    for (i = 1; i <= 4; i++)
    {
        head = (snake*)malloc(sizeof(snake));
        head->next = tail;
        head->x = 24 + 2 * i;
        head->y = 12;
        tail = head;
    }
    drawSnakeBody();
}

void drawSnakeBody()
{
    snake* p = head;
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    while (p != NULL)
    {
        Pos(p->x, p->y);
        printf("●");
        p = p->next;
    }
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void clearSnakeTail(snake* tailNode)
{
    Pos(tailNode->x, tailNode->y);
    printf("  ");
}

int biteself()
{
    snake* self = head->next;
    while (self != NULL)
    {
        if (self->x == head->x && self->y == head->y)
        {
            return 1;
        }
        self = self->next;
    }
    return 0;
}

void createfood()
{
    snake* food_1;
    srand((unsigned)time(NULL));
    food_1 = (snake*)malloc(sizeof(snake));

    int attempts = 0;
    while (1)
    {
        do {
            food_1->x = rand() % (MAP_WIDTH - 4) + 2;
        } while (food_1->x % 2 != 0);

        food_1->y = rand() % (MAP_HEIGHT - 2) + GAME_AREA_Y + 1;

        bool is_on_snake = false;
        q = head;
        while (q != NULL)
        {
            if (q->x == food_1->x && q->y == food_1->y)
            {
                is_on_snake = true;
                break;
            }
            q = q->next;
        }

        if (!is_on_snake)
            break;

        attempts++;
        if(attempts > 1000) break;
    }

    Pos(food_1->x, food_1->y);
    setConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
    printf("★");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    food = food_1;
}

void cantcrosswall()
{
    if (head->x <= 0 || head->x >= MAP_WIDTH - 2 ||
        head->y <= GAME_AREA_Y || head->y >= GAME_AREA_Y + MAP_HEIGHT)
    {
        endgamestatus = 1;
        endgame();
    }
}

void updateScore(int points)
{
    score += points;
    Pos(60, 25);
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    printf("当前得分: %d", score);
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void snakemove()
{
    snake* nexthead;
    cantcrosswall();

    nexthead = (snake*)malloc(sizeof(snake));

    switch(status)
    {
        case U:
            nexthead->x = head->x;
            nexthead->y = head->y - 1;
            break;
        case D:
            nexthead->x = head->x;
            nexthead->y = head->y + 1;
            break;
        case L:
            nexthead->x = head->x - 2;
            nexthead->y = head->y;
            break;
        case R:
            nexthead->x = head->x + 2;
            nexthead->y = head->y;
            break;
    }

    nexthead->next = head;
    head = nexthead;

    if (nexthead->x == food->x && nexthead->y == food->y)
    {
        setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
        q = head;
        while (q != NULL)
        {
            Pos(q->x, q->y);
            printf("●");
            q = q->next;
        }
        setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

        score += add;
        updateScore(0);

        Pos(food->x, food->y);
        setConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
        printf("★");
        setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

        createfood();
    }
    else
    {
        q = head;
        while (q->next->next != NULL)
        {
            Pos(q->x, q->y);
            printf("●");
            q = q->next;
        }

        snake* oldTail = q->next;
        Pos(oldTail->x, oldTail->y);
        printf("  ");
        free(oldTail);
        q->next = NULL;

        Pos(q->x, q->y);
        printf("●");
    }

    if (biteself() == 1)
    {
        endgamestatus = 2;
        endgame();
    }
}

void pause()
{
    gamePaused = 1;
    Pos(28, 14);
    setConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
    printf("╔════════════════════╗");
    Pos(28, 15);
    printf("║     游戏已暂停！     ║");
    Pos(28, 16);
    printf("║  按 SPACE 继续游戏  ║");
    Pos(28, 17);
    printf("╚════════════════════╝");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

    while(1)
    {
        Sleep(200);
        if(GetAsyncKeyState(VK_SPACE))
        {
            Pos(28, 14);
            printf("                        ");
            Pos(28, 15);
            printf("                        ");
            Pos(28, 16);
            printf("                        ");
            Pos(28, 17);
            printf("                        ");
            gamePaused = 0;
            break;
        }
    }
}

void gamecircle()
{
    status = R;

    while (1)
    {
        Pos(62, 25);
        printf("游戏时间: %ds", (int)(time(NULL) - gameStartTime));

        if (GetAsyncKeyState(VK_UP) && status != D && !gamePaused)
            status = U;
        else if (GetAsyncKeyState(VK_DOWN) && status != U && !gamePaused)
            status = D;
        else if (GetAsyncKeyState(VK_LEFT) && status != R && !gamePaused)
            status = L;
        else if (GetAsyncKeyState(VK_RIGHT) && status != L && !gamePaused)
            status = R;
        else if (GetAsyncKeyState(VK_SPACE))
            pause();
        else if (GetAsyncKeyState(VK_ESCAPE))
        {
            endgamestatus = 3;
            break;
        }
        else if (GetAsyncKeyState(VK_F1))
        {
            if (sleeptime >= 50 && !gamePaused)
            {
                sleeptime -= 30;
                add += 2;
                gameSpeedLevel++;
            }
        }
        else if (GetAsyncKeyState(VK_F2))
        {
            if (sleeptime < 350 && !gamePaused)
            {
                sleeptime += 30;
                add -= 2;
                if (add < 1) add = 1;
                gameSpeedLevel--;
                if(gameSpeedLevel < 1) gameSpeedLevel = 1;
            }
        }
        else if (GetAsyncKeyState(VK_F5))
        {
            showLogRight = !showLogRight;
            if (showLogRight)
            {
                showGameLogOnRight();
            }
            else
            {
                for (int i = 0; i < 30; i++)
                {
                    Pos(60, i);
                    printf("                                                  ");
                }
                drawInfoPanel();
            }
            Sleep(300);
        }

        if(!gamePaused)
        {
            snakemove();
            Sleep(sleeptime);
        }
    }
}

void welcometogame()
{
    drawUIFrame();
    
    Pos(30, 10);
    setConsoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    printf("╔════════════════════════════════════════╗");
    Pos(30, 11);
    printf("║         欢迎来到贪吃蛇游戏世界！         ║");
    Pos(30, 12);
    printf("╚════════════════════════════════════════╝");

    Pos(30, 14);
    setConsoleColor(FOREGROUND_CYAN | FOREGROUND_INTENSITY);
    printf("╔════════════════════════════════════════╗");
    Pos(30, 15);
    printf("║            游戏操作说明                 ║");
    Pos(30, 16);
    printf("╠════════════════════════════════════════╣");
    Pos(30, 17);
    printf("║  ↑↓←→ : 控制蛇的移动方向                ║");
    Pos(30, 18);
    printf("║  SPACE: 暂停/继续游戏                  ║");
    Pos(30, 19);
    printf("║  ESC  : 退出游戏                       ║");
    Pos(30, 20);
    printf("║  F1   : 加速（提高难度）               ║");
    Pos(30, 21);
    printf("║  F2   : 减速（降低难度）               ║");
    Pos(30, 22);
    printf("║  F5   : 显示/隐藏游戏历史记录          ║");
    Pos(30, 24);
    printf("╚════════════════════════════════════════╝");

    Pos(35, 26);
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    printf("按任意键开始游戏...");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    getch();
    system("cls");
}

void endgame()
{
    system("cls");
    recordGameLog();

    drawUIFrame();
    Pos(30, 10);
    setConsoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY);
    printf("╔════════════════════════════════════╗");
    Pos(30, 11);

    if (endgamestatus == 1)
        printf("║      撞墙了！游戏结束！             ║");
    else if (endgamestatus == 2)
        printf("║      咬到自己了！游戏结束！         ║");
    else if (endgamestatus == 3)
        printf("║      您已退出游戏                   ║");

    Pos(30, 12);
    printf("╠════════════════════════════════════╣");
    Pos(30, 13);
    printf("║                                    ║");
    Pos(30, 14);
    char info[50];
    sprintf(info, "║  您的得分: %d                      ║", score);
    printf("%s", info);

    int snakeLen = 0;
    snake* temp = head;
    while(temp != NULL) { snakeLen++; temp = temp->next; }
    sprintf(info, "║  蛇的长度: %d                      ║", snakeLen);
    Pos(30, 15);
    printf("%s", info);

    sprintf(info, "║  存活时间: %d秒                    ║", survivalTime);
    Pos(30, 16);
    printf("%s", info);

    Pos(30, 17);
    printf("║                                    ║");
    Pos(30, 18);
    printf("╚════════════════════════════════════╝");

    Pos(35, 20);
    setConsoleColor(FOREGROUND_YELLOW | FOREGROUND_INTENSITY);
    printf("游戏记录已保存！按任意键退出...");
    setConsoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

    freeSnakeList();
    getch();
    exit(0);
}

void gamestart()
{
    system("mode con cols=100 lines=35");
    system("chcp 65001 >nul");

    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cci;
    GetConsoleCursorInfo(hConsole, &cci);
    cci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &cci);

    drawLoadingBar();

    while (true) {
        if (!isUserRegistered())
            userRegister();
        if (userLogin())
            break;
    }

    initGameData();
    welcometogame();
    creatMap();
    initsnake();
    createfood();
}

int main()
{
    gamestart();
    gamecircle();
    endgame();
    return 0;
}