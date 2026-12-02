#define _CRT_SECURE_NO_WARNINGS
#define RAYGUI_IMPLEMENTATION
extern "C" {
#include "raylib.h"
#include "raygui.h"
}
#include<iostream>
#include<sstream>
#include <vector>
#include <queue>
#include <random>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm> 
#include <thread> 
#include "CanvasSaving.h"
#include "screenshot.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef NOGDI
#define NOGDI
#endif

#ifndef NOUSER
#define NOUSER
#endif

#include "PlayerConnect.h"

int receive_messages = 0;
int sent_messages = 0;

// 存储所有像素信息 - 修正：使用vector避免栈溢出
std::vector<std::vector<Pixel>> pixels;

//判断颜色是否相同，用于初期代码构建
bool is_color_equal(const Color& x, const Color& y) {
    return (x.r == y.r) && (x.g == y.g) && (x.b == y.b);
}

// 生成随机浮点数，也是初期代码构建
float RandomFloat(float min, float max) {
    return min + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (max - min)));
}

//获取距离，用于火焰等燃烧时判断是否可燃
float getdist(Vector2 v1, Vector2 v2) {
    return sqrt((v1.x - v2.x) * (v1.x - v2.x) + (v1.y - v2.y) * (v1.y - v2.y));
}

//设计初始化粒子和初始化大小尺寸
Color CurrentColor = { 250,235,215,255 };
enum Size { SMALL, MODERATE, LARGE };
Size size = MODERATE; //初始化粒子大小

//初始化设计UI尺寸
const int screenWidth = 1600;
const int screenHeight = 1200;
const int particlesPerClick = 5;

//连续化移动设计
Vector2 lastPos = { -1,-1 }; //用于绘制木头和墙的连续性移动--微分化
const float minmove = 10.0f; //用于绘制木头和墙的连续性移动--微分化

Vector2 lastwind = { -1,-1 };
bool active = false;
Vector2 winddir = { 0,0 };

//关键代码--判断是否在界内，每次bfs搜索都需要这个判据，防止索引爆炸，越界访问，以及非法访问导致的游戏被迫中止
bool isvalid(int x, int y) {
    if (x >= 0 && y >= 0 && x <= screenWidth / 10 && y <= screenHeight / 10) {
        return true;
    }
    return false;
}

// 获取当前颜色，用于最开始鼠标释放粒子时标示粒子种类，并对不同粒子加以不同的释放方式
Color GetCurrentColor() {
    return CurrentColor;
}

/*下面所有的颜色设计和随机颜色设计都由码农亲自调用电脑画板调试颜色，以保证颜色的最优性*/

// 对于叶子这种方块pixels，要获取随机的绿色
Color GetRandomGreen() {
    // 创建一些漂亮的颜色选项
    unsigned char g = static_cast<unsigned char> (rand() % 51 + 150);
    unsigned char r = static_cast<unsigned char> (rand() % 51 + 50);
    unsigned char b = static_cast<unsigned char> (rand() % 51);
    Color cc{ r,g,b,255 };
    return cc;
}

// 对于花朵这种方块pixels，要获取随机的鲜艳的颜色--红色到粉色
Color GetRandomFlower() {
    unsigned char g = static_cast<unsigned char> (rand() % 101);
    unsigned char r = static_cast<unsigned char> (rand() % 56 + 200);
    unsigned char b = static_cast<unsigned char> (rand() % 201);
    Color cc{ r,g,b,255 };
    return cc;
}

// 对于火焰这种pixels，要获取随机的亮丽的火焰颜色--红色到橙色
Color GetRandomFire() {
    unsigned char r = static_cast<unsigned char> (rand() % 21 + 220);
    unsigned char g = static_cast<unsigned char> (rand() % 31 + 120);
    unsigned char b = static_cast<unsigned char> (rand() % 41 + 80);
    unsigned char a = static_cast<unsigned char> (rand() % 56 + 200);
    Color cc{ r,g,b,a };
    return cc;
}

// 对于岩浆这种pixels，要获取比较浓郁的红色
Color GetRandomLava() {
    unsigned char r = static_cast<unsigned char> (rand() % 21 + 160);
    unsigned char g = static_cast<unsigned char> (rand() % 21 + 75);
    unsigned char b = static_cast<unsigned char> (rand() % 21 + 75);
    unsigned char a = static_cast<unsigned char> (rand() % 56 + 200);
    Color cc{ r,g,b,a };
    return cc;
}

// 对于烟雾这种pixels，要获取随机的灰色
Color GetRandomSmoke() {
    unsigned char r = static_cast<unsigned char> (rand() % 21 + 180);
    unsigned char g = static_cast<unsigned char> (rand() % 21 + 170);
    unsigned char b = static_cast<unsigned char> (rand() % 21 + 170);
    unsigned char a = static_cast<unsigned char> (rand() % 100 + 156);
    Color cc{ r,g,b,a };
    return cc;
}

// 对于水和岩浆碰撞，会产生黑曜石这一块，进行黑曜石的随机颜色选择，从哭泣的黑曜石 紫色 到黑曜石 黑色

Color GetRandomBlack() {
    unsigned char r = static_cast<unsigned char> (rand() % 31);
    unsigned char g = static_cast<unsigned char> (rand() % 11);
    unsigned char b = static_cast<unsigned char> (rand() % 61);
    Color cc{ r,g,b,255 };
    return cc;
}

/*下面的bool函数与上面的is_color_equal函数类似，但是更具有针对性，不做过多的注释，*/

bool iswater(Color c) {
    bool judge = (c.r == 88 && c.g == 195 && c.b == 224 && c.a == 255);
    return judge;
}

bool issand(Color c) {
    bool judge = (c.r == 250 && c.g == 235 && c.b == 215 && c.a == 255);
    return judge;
}

bool isseed(Color c) {
    bool judge = (c.r == 153 && c.g == 204 && c.b == 255 && c.a == 255);
    return judge;
}

bool isleaf(Color c) {
    bool judge = (c.g >= 150 && c.r <= 100 && c.b <= 50);
    return judge;
}

bool isflower(Color c) {
    bool judge = (c.r >= 200 && c.g <= 100 && c.b <= 200);
    return judge;
}

bool iswall(Color c) {
    bool judge = (c.r == 71 && c.g == 71 && c.b == 71 && c.a == 255);
    return judge;
}

bool iswood(Color c) {
    bool judge = (c.r == 106 && c.g == 88 && c.b == 79 && c.a == 255);
    return judge;
}

bool isfire(Color c) {
    bool judge = (c.r >= 220 && c.r <= 240 && c.g >= 120 && c.g <= 150 && c.b >= 80 && c.b <= 120);
    return judge;
}

bool islava(Color c) {
    bool judge = (c.r >= 160 && c.r <= 180 && c.g >= 75 && c.g <= 95 && c.b >= 75 && c.b <= 95);
    return judge;
}

bool issmoke(Color c) {
    bool judge = (c.r >= 180 && c.r <= 200 && c.g >= 170 && c.g <= 190 && c.b >= 170 && c.b <= 190);
    return judge;
}

bool isice(Color c) {
    bool judge = (c.r == 158 && c.g == 184 && c.b == 237 && c.a == 255);
    return judge;
}

bool isblackstone(Color c) {
    bool judge = (c.r > 0 && c.r <= 30 && c.r > 0 && c.g <= 10 && c.b > 0 && c.b <= 60);
    return judge;
}

bool isempty(Color c) {
    bool judge = (c.r == 0 && c.g == 0 && c.b == 0 && c.a == 0);
    return judge;
}

bool isgas(Color c) {
    bool judge = (c.r == 255 && c.g == 255 && c.b == 255 && c.a == 255);
    return judge;
}

bool isoil(Color c) {
    bool judge = (c.r == 0 && c.g == 0 && c.b == 0 && c.a == 255);
    return judge;
}

bool iswind(Color c) {
    bool judge = (c.r == 220 && c.g == 245 && c.b == 255 && c.a == 200);
    return judge;
}

bool can_grow(int x, int y) {
    int dx[8] = { 0,0,1,-1,1,-1,1,-1 };
    int dy[8] = { 1,-1,0,0,1,-1,-1,1 };
    int newx, newy;
    int cnt = 0;
    if (isleaf(pixels[x][y].color)) {
        for (int i = 0; i < 8; i++) {
            newx = x + dx[i];
            newy = y + dy[i];
            if (isvalid(newx, newy) && (pixels[newx][newy].is_used || isleaf(pixels[newx][newy].color) || isflower(pixels[newx][newy].color))) {
                ++cnt;
            }
            if (cnt > 4) return false;
        }
        if (cnt == 0) return false;
        return true;
    }
    return false;
}

void Process_Pixel_1() {
    for (int y = screenHeight / 10 - 2; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (pixels[x][y].is_used && !isleaf(pixels[x][y].color) && !isflower(pixels[x][y].color) && !iswall(pixels[x][y].color) && !iswood(pixels[x][y].color) && !isice(pixels[x][y].color) && !isfire(pixels[x][y].color) && !issmoke(pixels[x][y].color) && !isblackstone(pixels[x][y].color) && !isgas(pixels[x][y].color) && !iswind(pixels[x][y].color)) {
                if (!pixels[x][y + 1].is_used) {
                    // 移动到下方
                    pixels[x][y + 1] = pixels[x][y];
                    pixels[x][y] = { false, {0, 0, 0, 0} };
                }//遇水沉底不悬浮//遇岩浆悬浮不沉底
                else if (!iswater(pixels[x][y].color) && iswater(pixels[x][y + 1].color)) {
                    std::swap(pixels[x][y + 1].color, pixels[x][y].color);
                }
                else {
                    //如果是叶子，花瓣，还有黑曜石，不下落了，挺住，向左上和右上长
                    if (isleaf(pixels[x][y].color) || isflower(pixels[x][y].color)) {
                        continue;
                    }
                    //如果是水，那么左右摆动
                    else if (iswater(pixels[x][y].color) || (islava(pixels[x][y].color) && (rand() % 100 < 50)) || (isoil(pixels[x][y].color) && (rand() % 100 < 25))) {
                        int random = rand() % 2;//随机数：0向右；1向左
                        int tempx = x, tempy = y;
                        if (random == 0) {
                            //向右移动
                            while (tempx + 1 <= screenWidth / 10 && !pixels[tempx + 1][tempy].is_used && pixels[tempx][tempy + 1].is_used) {
                                pixels[tempx + 1][tempy] = pixels[tempx][tempy];
                                pixels[tempx][tempy] = { false, {0, 0, 0, 0} };
                                ++tempx;
                            }
                        }
                        else {
                            while (tempx - 1 >= 0 && !pixels[tempx - 1][tempy].is_used && pixels[tempx][tempy + 1].is_used) {
                                //向左移动
                                pixels[tempx - 1][tempy] = pixels[tempx][tempy];
                                pixels[tempx][tempy] = { false, {0, 0, 0, 0} };
                                --tempx;
                            }
                        }
                    }
                    else {
                        //不是水，那么自然向左下和右下填充
                        // 检查正下方
                        if (!pixels[x][y + 1].is_used) {
                            // 移动到下方
                            pixels[x][y + 1] = pixels[x][y];
                            pixels[x][y] = { false, {0, 0, 0, 0} };
                        }
                        // 检查左下方
                        else if (x > 0 && (!pixels[x - 1][y + 1].is_used || iswater(pixels[x - 1][y + 1].color))) {
                            if (iswater(pixels[x - 1][y + 1].color)) {
                                std::swap(pixels[x - 1][y + 1], pixels[x][y]);
                            }
                            else {
                                pixels[x - 1][y + 1] = pixels[x][y];
                                pixels[x][y] = { false, {0, 0, 0, 0} };
                            }
                        }
                        // 检查右下方
                        else if (x < screenWidth / 10 && (!pixels[x + 1][y + 1].is_used || iswater(pixels[x + 1][y + 1].color))) {
                            if (iswater(pixels[x + 1][y + 1].color)) {
                                std::swap(pixels[x + 1][y + 1], pixels[x][y]);
                            }
                            else {
                                pixels[x + 1][y + 1] = pixels[x][y];
                                pixels[x][y] = { false, {0, 0, 0, 0} };
                            }
                        }
                    }
                }
            }
        }
    }
}

void Process_Pixel_2() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (iswater(pixels[x][y].color) && rand() % 100 < 10) {
                const int dx[8] = { 0,0,1,-1,1,-1,1,-1 };
                const int dy[8] = { 1,-1,0,0,1,-1,-1,1 };
                int newx, newy;
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy)) {
                        if (isleaf(pixels[newx][newy].color) || isflower(pixels[newx][newy].color)) {
                            if (rand() % 100 < 50)
                                pixels[x][y].color = GetRandomGreen();
                            else {
                                pixels[x][y].color = { 0,0,0,0 };
                                pixels[x][y].is_used = false;
                            }
                        }
                    }
                }
            }
        }
    }
}

void Process_Pixel_3() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isseed(pixels[x][y].color)) {
                // 检查种子周围的8个方向
                const int dirX[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
                const int dirY[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
                bool hasAdjacentSeed = false;

                // 检查是否有相邻的固体（沙子）
                for (int d = 0; d < 8; d++) {
                    int nx = x + dirX[d];
                    int ny = y + dirY[d];

                    if (isvalid(nx, ny)) {
                        Color neighborColor = pixels[nx][ny].color;
                        if (issand(neighborColor) || isleaf(neighborColor)) { // 已有的树叶
                            hasAdjacentSeed = true;
                            break;
                        }
                    }
                }

                // 如果有相邻沙子，种子可以生长
                if (hasAdjacentSeed) {
                    // 概率生长（避免一次性长太多）
                    if (rand() % 100 < 3) { // 3%的概率每帧生长
                        // 尝试向上、左上、右上生长树叶
                        std::vector<std::pair<int, int>> growPositions = {
                            {x, y - 1},     // 正上方
                            {x - 1, y - 1},   // 左上方
                            {x + 1, y - 1},   // 右上方
                        };

                        // 随机选择1-3个位置生长
                        int growCount = rand() % 3 + 1;
                        //对上面的八个方向随机排序
                        std::random_device rd;
                        std::mt19937 g(rd());
                        std::shuffle(growPositions.begin(), growPositions.end(), g);

                        for (int i = 0; i < growCount; i++) {
                            //因为方向是随机排序的，所以取前三个就是取到三个里面任意三个
                            int gx = growPositions[i].first;
                            int gy = growPositions[i].second;
                            //记录生长位移指标

                            if (isvalid(gx, gy)) { //界内
                                if (!pixels[gx][gy].is_used) {
                                    // 生成随机的绿色树叶颜色
                                    pixels[gx][gy].is_used = true;
                                    pixels[gx][gy].color = GetRandomGreen();
                                }
                            }
                        }

                        // 种子本身也可能变成树叶的一部分
                        if (rand() % 100 < 30) { // 30%的概率种子变成树叶
                            pixels[x][y].color = GetRandomGreen();
                        }
                        else {
                            pixels[x][y].color = { 0, 0, 0, 0 };
                            pixels[x][y].is_used = false;
                        }
                    }
                }
            }

            // 长叶子 长花
            if (isleaf(pixels[x][y].color)) { // 识别各种绿色作为树叶
                int height = 0;
                int dx[8] = { 0,0,1,-1,1,-1,1,-1 };
                int dy[8] = { 1,-1,0,0,1,-1,-1,1 };
                int dir = rand() % 8;
                int newx, newy;
                for (int k = y + 1; k < screenHeight / 10; k++) {
                    if (issand(pixels[x][k].color)) {
                        height = k - y;
                        break;
                    }
                }
                // 长花
                if (height >= 15 && rand() % 100 < 1) {
                    newx = x + dx[dir];
                    newy = y + dy[dir];
                    if (isvalid(newx, newy) && !pixels[newx][newy].is_used) {
                        int nx, ny;
                        int cnt = 0;
                        for (int i = 0; i < 8; i++) {
                            nx = x + dx[i];
                            ny = y + dy[i];
                            if (isvalid(nx, ny) && (pixels[nx][ny].is_used || isleaf(pixels[nx][ny].color) || isflower(pixels[nx][ny].color))) {
                                ++cnt;
                            }
                            if (isvalid(nx, ny) && iswood(pixels[nx][ny].color)) {
                                cnt = 8;
                                break;
                            }
                        }
                        if (cnt < 4) {
                            pixels[newx][newy].color = GetRandomFlower();
                            pixels[newx][newy].is_used = true;
                        }
                    }
                }
                // 树叶有概率向周围蔓延
                if (rand() % 100 < 5 && rand() % 100 < 5) { // 0.25%的概率每帧蔓延
                    std::vector<std::pair<int, int>> growPositions = {
                        {x, y - 1},
                        {x - 1, y - 1},
                        {x + 1, y - 1},
                        {x - 1, y},
                        {x + 1, y},
                        {x, y + 1},
                        {x - 1, y + 1},
                        {x + 1, y + 1}
                    };

                    // 随机选择1-3个位置生长
                    int growCount = rand() % 3 + 1;
                    //对上面的八个方向随机排序
                    std::random_device rd;
                    std::mt19937 g(rd());
                    std::shuffle(growPositions.begin(), growPositions.end(), g);
                    // const int dirX[4] = { -1, 1, 0, 0 };
                    // const int dirY[4] = { 0, 0, -1, 1 };

                    // int dir = rand() % 4;
                    // int nx = x + dirX[dir];
                    // int ny = y + dirY[dir];
                    if (can_grow(x, y)) {
                        for (int i = 0; i < growCount; i++) {
                            int nx = growPositions[i].first;
                            int ny = growPositions[i].second;
                            if (isvalid(nx, ny) && !pixels[nx][ny].is_used) {
                                // 复制当前树叶颜色并稍微变化
                                Color currentLeaf = pixels[x][y].color;
                                Color newLeaf = {
                                    static_cast<unsigned char>(std::max(50, std::min(100, (int)currentLeaf.r + (rand() % 21 - 10)))),
                                    static_cast<unsigned char>(std::max(150, std::min(200, (int)currentLeaf.g + (rand() % 21 - 10)))),
                                    static_cast<unsigned char>(std::max(0, std::min(50, (int)currentLeaf.b + (rand() % 21 - 10)))),
                                    255
                                };

                                pixels[nx][ny].is_used = true;
                                pixels[nx][ny].color = newLeaf;
                            }
                        }
                    }
                }
            }

            //木头周围长叶子
            if (iswood(pixels[x][y].color)) {
                int dx[8] = { 0,0,1,-1,1,-1,1,-1 };
                int dy[8] = { 1,-1,0,0,1,-1,-1,1 };
                int newx, newy;
                bool growable = false;
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy) && isleaf(pixels[newx][newy].color)) {
                        growable = true;
                        break;
                    }
                }
                if (growable) {
                    for (int i = 0; i < 8; i++) {
                        newx = x + dx[i];
                        newy = y + dy[i];
                        if (isvalid(newx, newy) && !pixels[newx][newy].is_used && rand() % 100 < 1) {
                            pixels[newx][newy].color = GetRandomGreen();
                            pixels[newx][newy].is_used = true;
                        }
                    }
                }
            }
        }
    }
}

void Process_Pixel_4() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isfire(pixels[x][y].color) || islava(pixels[x][y].color)) {
                int dx[8] = { 0,0,1,-1,1,-1,1,-1 };
                int dy[8] = { 1,-1,0,0,1,-1,-1,1 };
                int newx, newy;
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy) && (isseed(pixels[newx][newy].color) || isleaf(pixels[newx][newy].color) || isflower(pixels[newx][newy].color) || isgas(pixels[newx][newy].color))) {
                        if (rand() % 100 < 75) {
                            pixels[newx][newy].color = GetRandomFire();
                        }
                    }
                }
                if (isfire(pixels[x][y].color) && rand() % 100 < 2.5) {
                    pixels[x][y].color = { 0,0,0,0 };
                    pixels[x][y].is_used = false;
                }
            }
        }
    }
}

void Process_Pixel_5() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isfire(pixels[x][y].color) || islava(pixels[x][y].color)) {
                int dx[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
                int dy[8] = { 1, -1, 0, 0, 1, -1, -1, 1 };
                int newx, newy;
                // 检查周围是否有木头
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy) && iswood(pixels[newx][newy].color)) {
                        // 有木头存在
                        // 尝试点燃木头
                        if (rand() % 100 < 10) {
                            pixels[newx][newy].color = GetRandomFire();
                        }
                    }
                }
                if (isfire(pixels[x][y].color) && rand() % 100 < 2.5) {
                    pixels[x][y].color = { 0,0,0,0 };
                    pixels[x][y].is_used = false;
                }
            }
        }
    }
}

void Process_Pixel_6() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isfire(pixels[x][y].color) || islava(pixels[x][y].color)) {
                int dx[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
                int dy[8] = { 1, -1, 0, 0, 1, -1, -1, 1 };
                int newx, newy;
                // 检查周围是否有冰
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy) && isice(pixels[newx][newy].color)) {
                        // 尝试点燃冰
                        if (rand() % 100 < 90) {
                            pixels[newx][newy].color = { 88,195,224,255 };
                        }
                        else {
                            pixels[newx][newy].color = { 0,0,0,0 };
                            pixels[newx][newy].is_used = false;
                        }
                    }
                }
                if (isfire(pixels[x][y].color) && rand() % 100 < 2.5) {
                    pixels[x][y].color = { 0,0,0,0 };
                    pixels[x][y].is_used = false;
                }
            }
        }
    }
}

void Process_Pixel_7() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (islava(pixels[x][y].color)) {
                int dx[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
                int dy[8] = { 1, -1, 0, 0, 1, -1, -1, 1 };
                int newx, newy;
                // 检查周围是否有水
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy) && iswater(pixels[newx][newy].color)) {
                        if (rand() % 100 < 90) {
                            pixels[newx][newy].color = { 211,211,211,255 };
                        }
                        else {
                            pixels[newx][newy].color = GetRandomBlack();
                        }
                    }
                }
            }
        }
    }
}

void Process_Pixel_8() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isgas(pixels[x][y].color)) {
                int dx[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
                int dy[8] = { 1, -1, 0, 0, 1, -1, -1, 1 };
                int newx, newy;
                std::vector<int> vv;
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy) && (!pixels[newx][newy].is_used || pixels[newx][newy].is_used && (isgas(pixels[newx][newy].color) || iswind(pixels[newx][newy].color)))) {
                        vv.push_back(i);
                    }
                    else {
                        pixels[x][y].color = { 0,0,0,0 };
                        pixels[x][y].is_used = false;
                    }
                }
                if (vv.size() == 0) continue;
                else {
                    int index = rand() % (vv.size());
                    newx = x + dx[vv[index]];
                    newy = y + dy[vv[index]];
                    std::swap(pixels[newx][newy], pixels[x][y]);
                }
            }
        }
    }
}

void Process_Pixel_9() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isfire(pixels[x][y].color) || islava(pixels[x][y].color)) {
                int dx[8] = { 0,0,1,-1,1,-1,1,-1 };
                int dy[8] = { 1,-1,0,0,1,-1,-1,1 };
                int newx, newy;
                for (int i = 0; i < 8; i++) {
                    newx = x + dx[i];
                    newy = y + dy[i];
                    if (isvalid(newx, newy) && (isoil(pixels[newx][newy].color))) {
                        pixels[newx][newy].color = GetRandomFire();
                        int t;
                        for (int i = 0; i < 5; i++) {
                            t = rand() % 20;
                            if (isvalid(newx, newy - t)) {
                                if (!pixels[newx][newy - t].is_used || isoil(pixels[newx][newy - t].color)) {
                                    pixels[newx][newy - t].color = GetRandomFire();
                                    pixels[newx][newy - t].is_used = true;
                                }
                            }
                        }
                    }
                }
                if (isfire(pixels[x][y].color) && rand() % 1000 < 1) {
                    pixels[x][y].color = { 0,0,0,0 };
                    pixels[x][y].is_used = false;
                }
            }
        }
    }
}

void Process_Pixel_10() {
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isfire(pixels[x][y].color)) {
                // 火焰有概率产生烟雾
                if (rand() % 100 < 3) { // 3%的概率产生烟雾
                    const int smokeDx[4] = { -1, 0, 1, 0 };
                    const int smokeDy[4] = { -1, -1, -1, -2 }; // 烟雾向上飘

                    for (int i = 0; i < 4; i++) {
                        int nx = x + smokeDx[i];
                        int ny = y + smokeDy[i];
                        if (isvalid(nx, ny) && !pixels[nx][ny].is_used) {
                            pixels[nx][ny].is_used = true;
                            pixels[nx][ny].color = GetRandomSmoke();
                        }
                    }
                }
            }
        }
    }
}

void Process_Pixel_11() {
    for (int y = 0; y < screenHeight / 10; y++) { // 从下往上处理烟雾
        for (int x = 0; x < screenWidth / 10; x++) {
            if (issmoke(pixels[x][y].color)) {
                // 烟雾向上飘
                if (y > 0 && !pixels[x][y - 1].is_used) {
                    pixels[x][y - 1] = pixels[x][y];
                    pixels[x][y] = { false, {0, 0, 0, 0} };
                }
                // 烟雾也有概率向左上或右上飘
                else if (y > 0) {
                    int dir = rand() % 2 == 0 ? -1 : 1;
                    int nx = x + dir;
                    if (isvalid(nx, y - 1) && !pixels[nx][y - 1].is_used) {
                        pixels[nx][y - 1] = pixels[x][y];
                        pixels[x][y] = { false, {0, 0, 0, 0} };
                    }
                }

                // 烟雾会慢慢消散
                if (rand() % 100 < 5) { // 5%的概率每帧消散
                    pixels[x][y].color = { 0, 0, 0, 0 };
                    pixels[x][y].is_used = false;
                }
            }
        }
    }
}

void Process_Pixel_12() {
    int dx[4] = { 0,0,1,-1 };
    int dy[4] = { 1,-1,0,0 };
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (isice(pixels[x][y].color)) {
                for (int i = 0; i < 4; i++) {
                    int newx = x + dx[i];
                    int newy = y + dy[i];
                    if (isvalid(newx, newy) && iswater(pixels[newx][newy].color) && rand() % 100 < 3) {
                        pixels[newx][newy].color = pixels[x][y].color;
                    }
                }
            }
        }
    }
}

void Process_Pixel_13() {
    if (!active) return;
    std::vector<std::pair<int, int> > windparticles; //存储有风的位点
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (iswind(pixels[x][y].color)) {
                windparticles.push_back({ x,y });
            }
        }
    }
    for (auto& it : windparticles) {
        int x = it.first;
        int y = it.second;
        int newx, newy;
        for (int i = -1; i <= 1; i++) {
            for (int j = -1; j <= 1; j++) {
                newx = x + i;
                newy = y + j;
                if (isvalid(newx, newy) && pixels[newx][newy].is_used) {
                    bool canblown = false;
                    if (issand(pixels[newx][newy].color) || isseed(pixels[newx][newy].color) || isleaf(pixels[newx][newy].color) || isflower(pixels[newx][newy].color) || issmoke(pixels[newx][newy].color) || isgas(pixels[newx][newy].color) || (iswater(pixels[newx][newy].color) && rand() % 100 < 70)) {
                        canblown = true;
                    }
                    if (canblown) {
                        float mx = winddir.x * 0.5f / 10 + RandomFloat(-abs(winddir.x * 0.02f), abs(winddir.x * 0.02f));
                        float my = winddir.y * 0.5f / 10 + RandomFloat(-abs(winddir.y * 0.02f), abs(winddir.y * 0.02f));
                        int tarx = static_cast<int> (newx + mx);
                        int tary = static_cast<int> (newy + my);
                        if (isvalid(tarx, tary)) {
                            // 如果目标位置为空，则移动粒子
                            if (!pixels[tarx][tary].is_used) {
                                pixels[tarx][tary] = pixels[newx][newy];
                                pixels[newx][newy].color = { 0, 0, 0, 0 };
                                pixels[newx][newy].is_used = false;
                            }
                            // 如果目标位置是风，则交换位置（让风看起来在推动粒子）
                            else if (iswind(pixels[tarx][tary].color)) {
                                std::swap(pixels[tarx][tary], pixels[newx][newy]);
                            }
                            // 如果目标位置是水，且有风，则交换位置（模拟风对水面的影响）
                            else if (iswater(pixels[tarx][tary].color) && rand() % 100 < 50) {
                                std::swap(pixels[tarx][tary], pixels[newx][newy]);
                            }
                        }
                    }
                }
            }
        }
    }
    windparticles.clear();

    //风粒子删除
    for (int y = screenHeight / 10; y >= 0; y--) {
        for (int x = 0; x < screenWidth / 10; x++) {
            if (iswind(pixels[x][y].color)) {
                if (rand() % 100 < 3) {
                    pixels[x][y].color = { 0, 0, 0, 0 };
                    pixels[x][y].is_used = false;
                }
            }
        }
    }
}

class PlayerConnecter : public P2PClient {
public:
    void StartReceiver() override {
        std::thread([this]() {
            Vector2 lastPos = { -1,-1 };
            Vector2 lastwind = { -1,-1 };
            while (true) {
                std::string message = this->ReceiveMessage();
                if (!message.empty()) {
                    //std::cout << "Received From Other Player: " << message << std::endl;
                    while (true) {
                        std::string str = message.substr(0, message.find("|"));
                        //std::cout << "Current message: " << str << std::endl;
                        // 这里添加消息处理逻辑
                        if (str == "released") {
                            receive_messages++;
                            lastPos = { -1,-1 };
                            lastwind = { -1,-1 };
                        }
                        else if (str == "space") {
                            receive_messages++;
                            for (int x = 0; x < screenWidth / 10 + 5; x++) {
                                for (int y = 0; y < screenHeight / 10 + 5; y++) {
                                    pixels[x][y].is_used = false;
                                    pixels[x][y].color = { 0, 0, 0, 0 };
                                }
                            }
                        }
                        else {
                            receive_messages++;
                            Vector2 mousePos;
                            Color CurrentColor;
                            Size size;
                            int tmp;
                            std::stringstream ss(str);
                            int r, g, b, a;
                            ss >> mousePos.x >> mousePos.y >> r >> g >> b >> a >> tmp;
                            CurrentColor.r = static_cast<unsigned char> (r);
                            CurrentColor.g = static_cast<unsigned char> (g);
                            CurrentColor.b = static_cast<unsigned char> (b);
                            CurrentColor.a = static_cast<unsigned char> (a);
                            if (tmp == 0) {
                                size = SMALL;
                            }
                            else if (tmp == 1) {
                                size = MODERATE;
                            }
                            else if (tmp == 2) {
                                size = LARGE;
                            }

                            //mousePos是当前的鼠标位置 CurrentColor当前颜色 size当前大小

                            //在这里实现方块放置
                            if (size == SMALL) {
                                if (isempty(CurrentColor)) {
                                    int x = static_cast<int>(mousePos.x / 10);
                                    int y = static_cast<int>(mousePos.y / 10);

                                    // 确保在边界内
                                    if (isvalid(x, y)) {
                                        if (pixels[x][y].is_used) {
                                            pixels[x][y].is_used = false;
                                            pixels[x][y].color = CurrentColor;
                                        }
                                    }
                                    if (lastPos.x >= 0) {
                                        float dist = getdist(lastPos, mousePos);
                                        float dist_x = mousePos.x - lastPos.x;
                                        float dist_y = mousePos.y - lastPos.y;
                                        if (dist > minmove) {
                                            int step = static_cast<int>(dist / 5.0f);
                                            for (int i = 0; i <= step; i++) {
                                                float k = static_cast<float> (i) / step;
                                                float pos_x = lastPos.x + dist_x * k;
                                                float pos_y = lastPos.y + dist_y * k;
                                                int x = static_cast<int>(pos_x / 10);
                                                int y = static_cast<int>(pos_y / 10);

                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = false;
                                                        pixels[x][y].color = CurrentColor;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    lastPos = mousePos;
                                }
                                else if ((isgas(CurrentColor))) {
                                    for (int i = -1; i <= 1; i++) {
                                        for (int j = -1 + abs(i); j <= 1 - abs(i); j++) {
                                            int x = static_cast<int>(mousePos.x / 10 + j);
                                            int y = static_cast<int>(mousePos.y / 10 - i);
                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = CurrentColor;
                                                }
                                            }
                                            if (lastPos.x >= 0) {
                                                float dist = getdist(lastPos, mousePos);
                                                float dist_x = mousePos.x - lastPos.x;
                                                float dist_y = mousePos.y - lastPos.y;
                                                if (dist > minmove) {
                                                    int step = static_cast<int>(dist / 5.0f);
                                                    for (int i = 0; i <= step; i++) {
                                                        float k = static_cast<float> (i) / step;
                                                        float pos_x = lastPos.x + dist_x * k;
                                                        float pos_y = lastPos.y + dist_y * k;
                                                        int x = static_cast<int>(pos_x / 10);
                                                        int y = static_cast<int>(pos_y / 10);

                                                        // 确保在边界内
                                                        if (isvalid(x, y)) {
                                                            if (!pixels[x][y].is_used) {
                                                                pixels[x][y].is_used = true;
                                                                pixels[x][y].color = CurrentColor;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    lastPos = mousePos;
                                }
                                else if (iswind(CurrentColor)) {
                                    for (int i = -1; i <= 1; i++) {
                                        for (int j = -1; j <= 1; j++) {
                                            int x = static_cast<int>(mousePos.x / 10 + i);
                                            int y = static_cast<int>(mousePos.y / 10 + j);
                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = CurrentColor;
                                                }
                                            }
                                            if (lastPos.x >= 0) {
                                                float dist = getdist(lastPos, mousePos);
                                                float dist_x = mousePos.x - lastPos.x;
                                                float dist_y = mousePos.y - lastPos.y;
                                                if (dist > minmove) {
                                                    int step = static_cast<int>(dist / 5.0f);
                                                    for (int i = 0; i <= step; i++) {
                                                        float k = static_cast<float> (i) / step;
                                                        float pos_x = lastPos.x + dist_x * k;
                                                        float pos_y = lastPos.y + dist_y * k;
                                                        for (int i = -1; i <= 1; i++) {
                                                            for (int j = -1; j <= 1; j++) {
                                                                int x = static_cast<int>(pos_x / 10 + i);
                                                                int y = static_cast<int>(pos_y / 10 + j);
                                                                // 确保在边界内
                                                                if (isvalid(x, y)) {
                                                                    if (!pixels[x][y].is_used) {
                                                                        pixels[x][y].is_used = true;
                                                                        pixels[x][y].color = CurrentColor;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if (lastwind.x >= 0) {
                                        winddir.x = mousePos.x - lastwind.x;
                                        winddir.y = mousePos.y - lastwind.y;
                                        active = true;
                                    }
                                    lastwind = mousePos;
                                    lastPos = mousePos;
                                }
                                else if (!pixels[mousePos.x / 10][mousePos.y / 10].is_used) {
                                    if (iswood(CurrentColor) || isice(CurrentColor) || iswall(CurrentColor)) {
                                        int x = static_cast<int>(mousePos.x / 10);
                                        int y = static_cast<int>(mousePos.y / 10);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (!pixels[x][y].is_used) {
                                                pixels[x][y].is_used = true;
                                                pixels[x][y].color = CurrentColor;
                                            }
                                        }
                                        if (lastPos.x >= 0) {
                                            float dist = getdist(lastPos, mousePos);
                                            float dist_x = mousePos.x - lastPos.x;
                                            float dist_y = mousePos.y - lastPos.y;
                                            float interval_x = dist_x / dist * 5.0f;
                                            float interval_y = dist_y / dist * 5.0f;
                                            if (dist > minmove) {
                                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                    int x = static_cast<int>(pos_x / 10);
                                                    int y = static_cast<int>(pos_y / 10);

                                                    // 确保在边界内
                                                    if (isvalid(x, y)) {
                                                        if (!pixels[x][y].is_used) {
                                                            pixels[x][y].is_used = true;
                                                            pixels[x][y].color = CurrentColor;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        lastPos = mousePos;
                                    }
                                    else if (isfire(CurrentColor)) {
                                        for (int i = 0; i <= 3; i++) {
                                            if (isvalid(mousePos.x / 10, mousePos.y / 10 - i) && !pixels[mousePos.x / 10][mousePos.y / 10 - i].is_used) {
                                                pixels[mousePos.x / 10][mousePos.y / 10 - i].is_used = true;
                                                pixels[mousePos.x / 10][mousePos.y / 10 - i].color = GetRandomFire();
                                            }
                                        }
                                    }
                                    else {
                                        int x = static_cast<int>(mousePos.x / 10);
                                        int y = static_cast<int>(mousePos.y / 10);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (!pixels[x][y].is_used) {
                                                pixels[x][y].is_used = true;
                                                pixels[x][y].color = CurrentColor;
                                            }
                                        }
                                        if (lastPos.x >= 0) {
                                            float dist = getdist(lastPos, mousePos);
                                            float dist_x = mousePos.x - lastPos.x;
                                            float dist_y = mousePos.y - lastPos.y;
                                            float interval_x = dist_x / dist * 5.0f;
                                            float interval_y = dist_y / dist * 5.0f;
                                            if (dist > minmove) {
                                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                    int x = static_cast<int>(pos_x / 10);
                                                    int y = static_cast<int>(pos_y / 10);

                                                    // 确保在边界内
                                                    if (isvalid(x, y)) {
                                                        if (!pixels[x][y].is_used) {
                                                            pixels[x][y].is_used = true;
                                                            pixels[x][y].color = CurrentColor;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            else if (size == MODERATE) {
                                if (isempty(CurrentColor)) {
                                    int x = static_cast<int>(mousePos.x / 10);
                                    int y = static_cast<int>(mousePos.y / 10);
                                    int newx, newy;
                                    for (int i = -1; i <= 1; i++) {
                                        for (int j = -1; j <= 1; j++) {
                                            newx = x + i;
                                            newy = y + j;
                                            // 确保在边界内
                                            if (isvalid(newx, newy)) {
                                                if (pixels[newx][newy].is_used) {
                                                    pixels[newx][newy].is_used = false;
                                                    pixels[newx][newy].color = CurrentColor;
                                                }
                                            }
                                        }
                                    }
                                    if (lastPos.x >= 0) {
                                        float dist = getdist(lastPos, mousePos);
                                        float dist_x = mousePos.x - lastPos.x;
                                        float dist_y = mousePos.y - lastPos.y;
                                        float interval_x = dist_x / dist * 5.0f;
                                        float interval_y = dist_y / dist * 5.0f;
                                        if (dist > minmove) {
                                            //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                            for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                for (int i = -1; i <= 1; i++) {
                                                    for (int j = -1; j <= 1; j++) {
                                                        int x = static_cast<int>(pos_x / 10 + i);
                                                        int y = static_cast<int>(pos_y / 10 + j);

                                                        // 确保在边界内
                                                        if (isvalid(x, y)) {
                                                            if (pixels[x][y].is_used) {
                                                                pixels[x][y].is_used = false;
                                                                pixels[x][y].color = CurrentColor;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    lastPos = mousePos;
                                }
                                else if (isgas(CurrentColor)) {
                                    for (int i = -3; i <= 3; i++) {
                                        for (int j = -3 + abs(i); j <= 3 - abs(i); j++) {
                                            int x = static_cast<int>(mousePos.x / 10 + j);
                                            int y = static_cast<int>(mousePos.y / 10 - i);
                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = CurrentColor;
                                                }
                                            }
                                            if (lastPos.x >= 0) {
                                                float dist = getdist(lastPos, mousePos);
                                                float dist_x = mousePos.x - lastPos.x;
                                                float dist_y = mousePos.y - lastPos.y;
                                                float interval_x = dist_x / dist * 5.0f;
                                                float interval_y = dist_y / dist * 5.0f;
                                                if (dist > minmove) {
                                                    int step = static_cast<int>(dist / 5.0f);
                                                    for (int i = 0; i <= step; i++) {
                                                        float k = static_cast<float> (i) / step;
                                                        float pos_x = lastPos.x + dist_x * k;
                                                        float pos_y = lastPos.y + dist_y * k;
                                                        int x = static_cast<int>(pos_x / 10);
                                                        int y = static_cast<int>(pos_y / 10);

                                                        // 确保在边界内
                                                        if (isvalid(x, y)) {
                                                            if (!pixels[x][y].is_used) {
                                                                pixels[x][y].is_used = true;
                                                                pixels[x][y].color = CurrentColor;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    lastPos = mousePos;
                                }
                                else if (!pixels[mousePos.x / 10][mousePos.y / 10].is_used) {
                                    if (iswall(CurrentColor)) {
                                        int dx[13] = { 0,0,0,1,-1,1,-1,1,-1,2,-2,0,0 };
                                        int dy[13] = { 0,1,-1,0,0,1,-1,-1,1,0,0,2,-2 };
                                        for (int i = 0; i < 13; i++) {
                                            int x = static_cast<int>(mousePos.x / 10 + dx[i]);
                                            int y = static_cast<int>(mousePos.y / 10 + dy[i]);

                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = CurrentColor;
                                                }
                                            }
                                        }
                                        if (lastPos.x >= 0) {
                                            float dist = getdist(lastPos, mousePos);
                                            float dist_x = mousePos.x - lastPos.x;
                                            float dist_y = mousePos.y - lastPos.y;
                                            float interval_x = dist_x / dist * 5.0f;
                                            float interval_y = dist_y / dist * 5.0f;
                                            if (dist > minmove) {
                                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                    int dx[13] = { 0,0,0,1,-1,1,-1,1,-1,2,-2,0,0 };
                                                    int dy[13] = { 0,1,-1,0,0,1,-1,-1,1,0,0,2,-2 };
                                                    for (int i = 0; i < 13; i++) {
                                                        int x = static_cast<int>(pos_x / 10 + dx[i]);
                                                        int y = static_cast<int>(pos_y / 10 + dy[i]);

                                                        // 确保在边界内
                                                        if (isvalid(x, y)) {
                                                            if (!pixels[x][y].is_used) {
                                                                pixels[x][y].is_used = true;
                                                                pixels[x][y].color = CurrentColor;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        lastPos = mousePos;
                                    }
                                    else if (iswood(CurrentColor) || isice(CurrentColor)) {
                                        for (int i = -1; i <= 1; i++) {
                                            for (int j = -1; j <= 1; j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + i);
                                                int y = static_cast<int>(mousePos.y / 10 + j);

                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (!pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = true;
                                                        pixels[x][y].color = CurrentColor;
                                                    }
                                                }
                                            }
                                        }
                                        if (lastPos.x >= 0) {
                                            float dist = getdist(lastPos, mousePos);
                                            float dist_x = mousePos.x - lastPos.x;
                                            float dist_y = mousePos.y - lastPos.y;
                                            float interval_x = dist_x / dist * 5.0f;
                                            float interval_y = dist_y / dist * 5.0f;
                                            if (dist > minmove) {
                                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                    for (int i = -1; i <= 1; i++) {
                                                        for (int j = -1; j <= 1; j++) {
                                                            int x = static_cast<int>(pos_x / 10 + i);
                                                            int y = static_cast<int>(pos_y / 10 + j);

                                                            // 确保在边界内
                                                            if (isvalid(x, y)) {
                                                                if (!pixels[x][y].is_used) {
                                                                    pixels[x][y].is_used = true;
                                                                    pixels[x][y].color = CurrentColor;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        lastPos = mousePos;
                                    }
                                    else if (isfire(CurrentColor)) {
                                        int dx[4] = { 0,1,-1,0 };
                                        int dy[4] = { 1,1,1,2 };
                                        for (int i = 0; i < 4; i++) {
                                            int x = static_cast<int>(mousePos.x / 10 + dx[i]);
                                            int y = static_cast<int>(mousePos.y / 10 + dy[i]);

                                            // 确保在边界内
                                            if (isvalid(x, y) && !pixels[x][y].is_used) {
                                                pixels[x][y].is_used = true;
                                                pixels[x][y].color = GetRandomFire();
                                            }
                                        }
                                        for (int i = 0; i < 6; i++) {
                                            for (int j = -2 + i / 2; j <= 2 - i / 2; j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + j);
                                                int y = static_cast<int>(mousePos.y / 10 - i);
                                                if (isvalid(x, y) && !pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = GetRandomFire();
                                                }
                                            }
                                        }
                                    }
                                    else if ((iswind(CurrentColor))) {
                                        for (int i = -2; i <= 2; i++) {
                                            for (int j = -2; j <= 2; j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + j);
                                                int y = static_cast<int>(mousePos.y / 10 - i);
                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (!pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = true;
                                                        pixels[x][y].color = CurrentColor;
                                                    }
                                                }
                                                if (lastPos.x >= 0) {
                                                    float dist = getdist(lastPos, mousePos);
                                                    float dist_x = mousePos.x - lastPos.x;
                                                    float dist_y = mousePos.y - lastPos.y;
                                                    if (dist > minmove) {
                                                        int step = static_cast<int>(dist / 5.0f);
                                                        for (int i = 0; i <= step; i++) {
                                                            float k = static_cast<float> (i) / step;
                                                            float pos_x = lastPos.x + dist_x * k;
                                                            float pos_y = lastPos.y + dist_y * k;
                                                            for (int i = -2; i <= 2; i++) {
                                                                for (int j = -2; j <= 2; j++) {
                                                                    int x = static_cast<int>(pos_x / 10 + i);
                                                                    int y = static_cast<int>(pos_y / 10 + j);
                                                                    // 确保在边界内
                                                                    if (isvalid(x, y)) {
                                                                        if (!pixels[x][y].is_used) {
                                                                            pixels[x][y].is_used = true;
                                                                            pixels[x][y].color = CurrentColor;
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        if (lastwind.x >= 0) {
                                            winddir.x = mousePos.x - lastwind.x;
                                            winddir.y = mousePos.y - lastwind.y;
                                            active = true;
                                        }
                                        lastwind = mousePos;
                                        lastPos = mousePos;
                                    }
                                    else {
                                        for (int i = 0; i < particlesPerClick * 1; i++) {
                                            int x = static_cast<int>(RandomFloat(mousePos.x / 10 - 1, mousePos.x / 10 + 1));
                                            int y = static_cast<int>(RandomFloat(mousePos.y / 10 + 1, mousePos.y / 10 + 3));

                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = CurrentColor;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            else if (size == LARGE) {
                                if (isempty(CurrentColor)) {
                                    int x = static_cast<int>(mousePos.x / 10);
                                    int y = static_cast<int>(mousePos.y / 10);
                                    int newx, newy;
                                    for (int i = -3; i <= 3; i++) {
                                        for (int j = -3; j <= 3; j++) {
                                            newx = x + i;
                                            newy = y + j;
                                            // 确保在边界内
                                            if (isvalid(newx, newy)) {
                                                if (pixels[newx][newy].is_used) {
                                                    pixels[newx][newy].is_used = false;
                                                    pixels[newx][newy].color = CurrentColor;
                                                }
                                            }
                                        }
                                    }
                                    if (lastPos.x >= 0) {
                                        float dist = getdist(lastPos, mousePos);
                                        float dist_x = mousePos.x - lastPos.x;
                                        float dist_y = mousePos.y - lastPos.y;
                                        float interval_x = dist_x / dist * 5.0f;
                                        float interval_y = dist_y / dist * 5.0f;
                                        if (dist > minmove) {
                                            //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                            for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                for (int i = -3; i <= 3; i++) {
                                                    for (int j = -3; j <= 3; j++) {
                                                        int x = static_cast<int>(pos_x / 10 + i);
                                                        int y = static_cast<int>(pos_y / 10 + j);

                                                        // 确保在边界内
                                                        if (isvalid(x, y)) {
                                                            if (pixels[x][y].is_used) {
                                                                pixels[x][y].is_used = false;
                                                                pixels[x][y].color = CurrentColor;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    lastPos = mousePos;
                                }
                                else if (isgas(CurrentColor)) {
                                    for (int i = -5; i <= 5; i++) {
                                        for (int j = -5 + abs(i); j <= 5 - abs(i); j++) {
                                            int x = static_cast<int>(mousePos.x / 10 + j);
                                            int y = static_cast<int>(mousePos.y / 10 - i);
                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = CurrentColor;
                                                }
                                            }
                                            if (lastPos.x >= 0) {
                                                float dist = getdist(lastPos, mousePos);
                                                float dist_x = mousePos.x - lastPos.x;
                                                float dist_y = mousePos.y - lastPos.y;
                                                float interval_x = dist_x / dist * 5.0f;
                                                float interval_y = dist_y / dist * 5.0f;
                                                if (dist > minmove) {
                                                    int step = static_cast<int>(dist / 5.0f);
                                                    for (int i = 0; i <= step; i++) {
                                                        float k = static_cast<float> (i) / step;
                                                        float pos_x = lastPos.x + dist_x * k;
                                                        float pos_y = lastPos.y + dist_y * k;
                                                        int x = static_cast<int>(pos_x / 10);
                                                        int y = static_cast<int>(pos_y / 10);

                                                        // 确保在边界内
                                                        if (isvalid(x, y)) {
                                                            if (!pixels[x][y].is_used) {
                                                                pixels[x][y].is_used = true;
                                                                pixels[x][y].color = CurrentColor;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    lastPos = mousePos;
                                }
                                else if (!pixels[mousePos.x / 10][mousePos.y / 10].is_used) {
                                    if (iswall(CurrentColor)) {
                                        for (int i = -3; i <= 3; i++) {
                                            for (int j = -3 + abs(i); j <= 3 - abs(i); j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + i);
                                                int y = static_cast<int>(mousePos.y / 10 + j);

                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (!pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = true;
                                                        pixels[x][y].color = CurrentColor;
                                                    }
                                                }
                                            }
                                        }
                                        if (lastPos.x >= 0) {
                                            float dist = getdist(lastPos, mousePos);
                                            float dist_x = mousePos.x - lastPos.x;
                                            float dist_y = mousePos.y - lastPos.y;
                                            float interval_x = dist_x / dist * 5.0f;
                                            float interval_y = dist_y / dist * 5.0f;
                                            if (dist > minmove) {
                                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                    for (int i = -3; i <= 3; i++) {
                                                        for (int j = -3 + abs(i); j <= 3 - abs(i); j++) {
                                                            int x = static_cast<int>(pos_x / 10 + i);
                                                            int y = static_cast<int>(pos_y / 10 + j);

                                                            // 确保在边界内
                                                            if (isvalid(x, y)) {
                                                                if (!pixels[x][y].is_used) {
                                                                    pixels[x][y].is_used = true;
                                                                    pixels[x][y].color = CurrentColor;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        lastPos = mousePos;
                                    }
                                    else if (iswood(CurrentColor) || isice(CurrentColor)) {
                                        for (int i = -2; i <= 2; i++) {
                                            for (int j = -2; j <= 2; j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + i);
                                                int y = static_cast<int>(mousePos.y / 10 + j);

                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (!pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = true;
                                                        pixels[x][y].color = CurrentColor;
                                                    }
                                                }
                                            }
                                        }
                                        if (lastPos.x >= 0) {
                                            float dist = getdist(lastPos, mousePos);
                                            float dist_x = mousePos.x - lastPos.x;
                                            float dist_y = mousePos.y - lastPos.y;
                                            float interval_x = dist_x / dist * 5.0f;
                                            float interval_y = dist_y / dist * 5.0f;
                                            if (dist > minmove) {
                                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                                    for (int i = -2; i <= 2; i++) {
                                                        for (int j = -2; j <= 2; j++) {
                                                            int x = static_cast<int>(pos_x / 10 + i);
                                                            int y = static_cast<int>(pos_y / 10 + j);

                                                            // 确保在边界内
                                                            if (isvalid(x, y)) {
                                                                if (!pixels[x][y].is_used) {
                                                                    pixels[x][y].is_used = true;
                                                                    pixels[x][y].color = CurrentColor;
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        lastPos = mousePos;
                                    }
                                    else if (isfire(CurrentColor)) {
                                        for (int i = -4; i < 0; i++) {
                                            for (int j = -4 - i; j <= 4 + i; j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + j);
                                                int y = static_cast<int>(mousePos.y / 10 - i);

                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (!pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = true;
                                                        pixels[x][y].color = GetRandomFire();
                                                    }
                                                }
                                            }
                                        }
                                        for (int i = 0; i < 10; i++) {
                                            for (int j = -4 + i / 2; j <= 4 - i / 2; j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + j);
                                                int y = static_cast<int>(mousePos.y / 10 - i);
                                                if (isvalid(x, y) && !pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = GetRandomFire();
                                                }
                                            }
                                        }
                                    }
                                    else if ((iswind(CurrentColor))) {
                                        for (int i = -3; i <= 3; i++) {
                                            for (int j = -3; j <= 3; j++) {
                                                int x = static_cast<int>(mousePos.x / 10 + j);
                                                int y = static_cast<int>(mousePos.y / 10 - i);
                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (!pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = true;
                                                        pixels[x][y].color = CurrentColor;
                                                    }
                                                }
                                                if (lastPos.x >= 0) {
                                                    float dist = getdist(lastPos, mousePos);
                                                    float dist_x = mousePos.x - lastPos.x;
                                                    float dist_y = mousePos.y - lastPos.y;
                                                    if (dist > minmove) {
                                                        int step = static_cast<int>(dist / 5.0f);
                                                        for (int i = 0; i <= step; i++) {
                                                            float k = static_cast<float> (i) / step;
                                                            float pos_x = lastPos.x + dist_x * k;
                                                            float pos_y = lastPos.y + dist_y * k;
                                                            for (int i = -3; i <= 3; i++) {
                                                                for (int j = -3; j <= 3; j++) {
                                                                    int x = static_cast<int>(pos_x / 10 + i);
                                                                    int y = static_cast<int>(pos_y / 10 + j);
                                                                    // 确保在边界内
                                                                    if (isvalid(x, y)) {
                                                                        if (!pixels[x][y].is_used) {
                                                                            pixels[x][y].is_used = true;
                                                                            pixels[x][y].color = CurrentColor;
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        if (lastwind.x >= 0) {
                                            winddir.x = mousePos.x - lastwind.x;
                                            winddir.y = mousePos.y - lastwind.y;
                                            active = true;
                                        }
                                        lastwind = mousePos;
                                        lastPos = mousePos;
                                    }
                                    else {
                                        for (int i = 0; i < particlesPerClick * 3; i++) {
                                            int x = static_cast<int>(RandomFloat(mousePos.x / 10 - 3, mousePos.x / 10 + 3));
                                            int y = static_cast<int>(RandomFloat(mousePos.y / 10 + 1, mousePos.y / 10 + 4));

                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = CurrentColor;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        if (message.find("|") == message.size() - 1) break;
                        message = message.substr(message.find("|") + 1);
                    }
                }
                else {
                    break;
                }
            }
            }).detach();
    }
};

bool state = false;
std::string IP;
PlayerConnecter client;
bool is_visiting = false;




void canvasReadyToLoad() {
    is_visiting = true;
    std::cout << "Received. Load Canvas." << std::endl;
    Canvas canvas1("tmp_for_load.SeedRiseCanvas");
    pixels = canvas1.LoadFromFile();
    is_visiting = false;
}


int main(int argc, char* argv[]) {

    pixels.resize(screenWidth / 10 + 5, std::vector<Pixel>(screenHeight / 10 + 5));

    std::string op = argv[1];
    std::string username = argv[2];
    if (op == "Load") {
        Canvas canvas1(username + ".SeedRiseCanvas");
        pixels = canvas1.LoadFromFile();
    }

    IP = username;
    if (op == "Client") {
        remove("./tmp_send.SeedRiseCanvas");
        if (!client.ConnectToPeer(IP, 9999)) {
            std::cout << "Failed to connect to peer.\n";
        }

        std::cout << "Starting Canvas sync.\n";
        std::thread([]() {
            std::this_thread::sleep_for(std::chrono::seconds(5));
            while (true) {
                Canvas canvas1(pixels);
                canvas1.SaveToFile("tmp_send.SeedRiseCanvas");
                Send_sync_canvas(IP);
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            }).detach();

    }

    if (op == "Server") {
        remove("./tmp_for_load.SeedRiseCanvas");
        // 作为服务器等待连接s
        if (!client.StartAsServer(9999)) {
            std::cout << "Failed to start as server.\n";
        }
        std::cout << "Starting Canvas sync.\n";

        std::thread([]() {
            Receive_sync_canvas(canvasReadyToLoad);
            }).detach();

        //std::thread([]() {
        //    std::this_thread::sleep_for(std::chrono::seconds(7));
        //    while (true) {
        //        Canvas canvas1("tmp_for_load.SeedRiseCanvas");
        //        pixels = canvas1.LoadFromFile();
        //        std::this_thread::sleep_for(std::chrono::seconds(2));
        //    }
        //    }).detach();
    }


    // 启动接收线程
    client.StartReceiver();

    // 初始化窗口
    InitWindow(screenWidth + 400, screenHeight, "SeedRise");

    // 加载字体
    Font chineseFont = LoadFont("consola.ttf");
    if (chineseFont.texture.id == 0) {
        // 如果加载失败，使用默认字体
        chineseFont = GetFontDefault();
    }

    // 初始化随机种子
    srand(time(NULL));

    // 粒子生成参数
    // 是否显示调试信息
    bool showDebug = true;

    // 背景颜色（渐变）
    Color bgTop = { 240, 255, 255, 255 };
    Color bgBottom = { 127, 255, 212, 255 };

    SetTargetFPS(90);

    int new_count = 0;


    // 主游戏循环
    while (!WindowShouldClose()) {
        // 新建画布时初始化放入沙子和种子
        //200, 600 -> 1400, 500
        //per fps 12, 1
        //20, 60 -> 140, 50
        //per fps 
        if (op == "New" && new_count <= 100) {
            new_count++;
            for (int i = 1; i <= 12; i++) {
                int x = static_cast<int>((200 + 12 * new_count + i) / 10);
                int y = static_cast<int>((600 - new_count * 2) / 10);
                int newx, newy;
                for (int i = -1; i <= GetRandomValue(0, 2); i++) {
                    for (int j = -1; j <= GetRandomValue(0, 2); j++) {
                        newx = x + i;
                        newy = y + j;
                        // 确保在边界内
                        if (isvalid(newx, newy)) {
                            pixels[newx][newy].is_used = true;
                            pixels[newx][newy].color = { 250,235,215,255 };
                        }
                    }
                }
            }
        }
        if (op == "New" && new_count <= 150 && new_count >= 100) {
            new_count++;
            for (int i = 1; i <= 1; i++) {
                int x = static_cast<int>(GetRandomValue(200, 1400) / 10);
                int y = static_cast<int>(GetRandomValue(0, 300) / 10);
                int newx, newy;
                for (int i = -1; i <= GetRandomValue(0, 2); i++) {
                    for (int j = -1; j <= GetRandomValue(0, 2); j++) {
                        newx = x + i;
                        newy = y + j;
                        // 确保在边界内
                        if (isvalid(newx, newy)) {
                            pixels[newx][newy].is_used = true;
                            pixels[newx][newy].color = { 153,204,255,255 };
                        }
                    }
                }
            }
        }

        // 获取鼠标位置
        Vector2 mousePos = GetMousePosition();

        if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            if (mousePos.x >= 0 && mousePos.x <= 1600 && mousePos.y >= 0 && mousePos.y <= 1200) {
                state = true;
                client.SendMessage(std::to_string(mousePos.x) + " " + std::to_string(mousePos.y) + " "
                    + std::to_string(CurrentColor.r) + " " + std::to_string(CurrentColor.g) + " "
                    + std::to_string(CurrentColor.b) + " " + std::to_string(CurrentColor.a) + " "
                    + std::to_string(size) + "|");
                sent_messages++;
            }
        }

        if (state && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            state = false;
            client.SendMessage("released|");
            sent_messages++;
        }

        if (IsKeyPressed(KEY_SPACE)) {
            client.SendMessage("space|");
            sent_messages++;
        }
        
        if (mousePos.x >= 0 && mousePos.x <= 1600 && mousePos.y >= 0 && mousePos.y <= 1200 && (!is_visiting)) {
            // 鼠标点击生成粒子，粒子非种子，连续下落
            if (size == SMALL) {
                if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                    lastPos = { -1,-1 };
                    lastwind = { -1,-1 };
                }
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && isempty(GetCurrentColor())) {
                    int x = static_cast<int>(mousePos.x / 10);
                    int y = static_cast<int>(mousePos.y / 10);

                    // 确保在边界内
                    if (isvalid(x, y)) {
                        if (pixels[x][y].is_used) {
                            pixels[x][y].is_used = false;
                            pixels[x][y].color = GetCurrentColor();
                        }
                    }
                    if (lastPos.x >= 0) {
                        float dist = getdist(lastPos, mousePos);
                        float dist_x = mousePos.x - lastPos.x;
                        float dist_y = mousePos.y - lastPos.y;
                        float interval_x = dist_x / dist * 5.0f;
                        float interval_y = dist_y / dist * 5.0f;
                        if (dist > minmove) {
                            int step = static_cast<int>(dist / 5.0f);
                            for (int i = 0; i <= step; i++) {
                                float k = static_cast<float> (i) / step;
                                float pos_x = lastPos.x + dist_x * k;
                                float pos_y = lastPos.y + dist_y * k;
                                int x = static_cast<int>(pos_x / 10);
                                int y = static_cast<int>(pos_y / 10);

                                // 确保在边界内
                                if (isvalid(x, y)) {
                                    if (pixels[x][y].is_used) {
                                        pixels[x][y].is_used = false;
                                        pixels[x][y].color = GetCurrentColor();
                                    }
                                }
                            }
                        }
                    }
                    lastPos = mousePos;
                }
                else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && (isgas(GetCurrentColor()))) {
                    for (int i = -1; i <= 1; i++) {
                        for (int j = -1 + abs(i); j <= 1 - abs(i); j++) {
                            int x = static_cast<int>(mousePos.x / 10 + j);
                            int y = static_cast<int>(mousePos.y / 10 - i);
                            // 确保在边界内
                            if (isvalid(x, y)) {
                                if (!pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetCurrentColor();
                                }
                            }
                            if (lastPos.x >= 0) {
                                float dist = getdist(lastPos, mousePos);
                                float dist_x = mousePos.x - lastPos.x;
                                float dist_y = mousePos.y - lastPos.y;
                                if (dist > minmove) {
                                    int step = static_cast<int>(dist / 5.0f);
                                    for (int i = 0; i <= step; i++) {
                                        float k = static_cast<float> (i) / step;
                                        float pos_x = lastPos.x + dist_x * k;
                                        float pos_y = lastPos.y + dist_y * k;
                                        int x = static_cast<int>(pos_x / 10);
                                        int y = static_cast<int>(pos_y / 10);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (!pixels[x][y].is_used) {
                                                pixels[x][y].is_used = true;
                                                pixels[x][y].color = GetCurrentColor();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    lastPos = mousePos;
                }
                else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && (iswind(GetCurrentColor()))) {
                    for (int i = -1; i <= 1; i++) {
                        for (int j = -1; j <= 1; j++) {
                            int x = static_cast<int>(mousePos.x / 10 + i);
                            int y = static_cast<int>(mousePos.y / 10 + j);
                            // 确保在边界内
                            if (isvalid(x, y)) {
                                if (!pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetCurrentColor();
                                }
                            }
                            if (lastPos.x >= 0) {
                                float dist = getdist(lastPos, mousePos);
                                float dist_x = mousePos.x - lastPos.x;
                                float dist_y = mousePos.y - lastPos.y;
                                if (dist > minmove) {
                                    int step = static_cast<int>(dist / 5.0f);
                                    for (int i = 0; i <= step; i++) {
                                        float k = static_cast<float> (i) / step;
                                        float pos_x = lastPos.x + dist_x * k;
                                        float pos_y = lastPos.y + dist_y * k;
                                        for (int i = -1; i <= 1; i++) {
                                            for (int j = -1; j <= 1; j++) {
                                                int x = static_cast<int>(pos_x / 10 + i);
                                                int y = static_cast<int>(pos_y / 10 + j);
                                                // 确保在边界内
                                                if (isvalid(x, y)) {
                                                    if (!pixels[x][y].is_used) {
                                                        pixels[x][y].is_used = true;
                                                        pixels[x][y].color = GetCurrentColor();
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (lastwind.x >= 0) {
                        winddir.x = mousePos.x - lastwind.x;
                        winddir.y = mousePos.y - lastwind.y;
                        active = true;
                    }
                    lastwind = mousePos;
                    lastPos = mousePos;
                }
                else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && !pixels[mousePos.x / 10][mousePos.y / 10].is_used /*&& !is_color_equal(GetCurrentColor(),{ 153,204,255,255 })*/) {
                    if (iswood(GetCurrentColor()) || isice(GetCurrentColor()) || iswall(GetCurrentColor())) {
                        int x = static_cast<int>(mousePos.x / 10);
                        int y = static_cast<int>(mousePos.y / 10);

                        // 确保在边界内
                        if (isvalid(x, y)) {
                            if (!pixels[x][y].is_used) {
                                pixels[x][y].is_used = true;
                                pixels[x][y].color = GetCurrentColor();
                            }
                        }
                        if (lastPos.x >= 0) {
                            float dist = getdist(lastPos, mousePos);
                            float dist_x = mousePos.x - lastPos.x;
                            float dist_y = mousePos.y - lastPos.y;
                            float interval_x = dist_x / dist * 5.0f;
                            float interval_y = dist_y / dist * 5.0f;
                            if (dist > minmove) {
                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                    int x = static_cast<int>(pos_x / 10);
                                    int y = static_cast<int>(pos_y / 10);

                                    // 确保在边界内
                                    if (isvalid(x, y)) {
                                        if (!pixels[x][y].is_used) {
                                            pixels[x][y].is_used = true;
                                            pixels[x][y].color = GetCurrentColor();
                                        }
                                    }
                                }
                            }
                        }
                        lastPos = mousePos;
                    }
                    else if (isfire(GetCurrentColor())) {
                        for (int i = 0; i <= 3; i++) {
                            if (isvalid(mousePos.x / 10, mousePos.y / 10 - i) && !pixels[mousePos.x / 10][mousePos.y / 10 - i].is_used) {
                                pixels[mousePos.x / 10][mousePos.y / 10 - i].is_used = true;
                                pixels[mousePos.x / 10][mousePos.y / 10 - i].color = GetRandomFire();
                            }
                        }
                    }
                    else {
                        int x = static_cast<int>(mousePos.x / 10);
                        int y = static_cast<int>(mousePos.y / 10);

                        // 确保在边界内
                        if (isvalid(x, y)) {
                            if (!pixels[x][y].is_used) {
                                pixels[x][y].is_used = true;
                                pixels[x][y].color = GetCurrentColor();
                            }
                        }
                        if (lastPos.x >= 0) {
                            float dist = getdist(lastPos, mousePos);
                            float dist_x = mousePos.x - lastPos.x;
                            float dist_y = mousePos.y - lastPos.y;
                            float interval_x = dist_x / dist * 5.0f;
                            float interval_y = dist_y / dist * 5.0f;
                            if (dist > minmove) {
                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                    int x = static_cast<int>(pos_x / 10);
                                    int y = static_cast<int>(pos_y / 10);

                                    // 确保在边界内
                                    if (isvalid(x, y)) {
                                        if (!pixels[x][y].is_used) {
                                            pixels[x][y].is_used = true;
                                            pixels[x][y].color = GetCurrentColor();
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                // 鼠标点击生成粒子，粒子是种子，单击下落
                //else if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !pixels[mousePos.x/10][mousePos.y/10].is_used && is_color_equal(GetCurrentColor(),{ 153,204,255,255 })){
                //    int x = static_cast<int>(mousePos.x/10);
                //    int y = static_cast<int>(mousePos.y/10);

                //    // 确保在边界内
                //    if (isvalid(x,y)) {
                //        if(!pixels[x][y].is_used){
                //            pixels[x][y].is_used = true;
                //            pixels[x][y].color = GetCurrentColor();
                //        }
                //    }
                //}
            }
            else if (size == MODERATE) {
                if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                    lastPos = { -1,-1 };
                    lastwind = { -1,-1 };
                }
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && isempty(GetCurrentColor())) {
                    int x = static_cast<int>(mousePos.x / 10);
                    int y = static_cast<int>(mousePos.y / 10);
                    int newx, newy;
                    for (int i = -1; i <= 1; i++) {
                        for (int j = -1; j <= 1; j++) {
                            newx = x + i;
                            newy = y + j;
                            // 确保在边界内
                            if (isvalid(newx, newy)) {
                                if (pixels[newx][newy].is_used) {
                                    pixels[newx][newy].is_used = false;
                                    pixels[newx][newy].color = GetCurrentColor();
                                }
                            }
                        }
                    }
                    if (lastPos.x >= 0) {
                        float dist = getdist(lastPos, mousePos);
                        float dist_x = mousePos.x - lastPos.x;
                        float dist_y = mousePos.y - lastPos.y;
                        float interval_x = dist_x / dist * 5.0f;
                        float interval_y = dist_y / dist * 5.0f;
                        if (dist > minmove) {
                            //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                            for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                for (int i = -1; i <= 1; i++) {
                                    for (int j = -1; j <= 1; j++) {
                                        int x = static_cast<int>(pos_x / 10 + i);
                                        int y = static_cast<int>(pos_y / 10 + j);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (pixels[x][y].is_used) {
                                                pixels[x][y].is_used = false;
                                                pixels[x][y].color = GetCurrentColor();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    lastPos = mousePos;
                }
                else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && isgas(GetCurrentColor())) {
                    for (int i = -3; i <= 3; i++) {
                        for (int j = -3 + abs(i); j <= 3 - abs(i); j++) {
                            int x = static_cast<int>(mousePos.x / 10 + j);
                            int y = static_cast<int>(mousePos.y / 10 - i);
                            // 确保在边界内
                            if (isvalid(x, y)) {
                                if (!pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetCurrentColor();
                                }
                            }
                            if (lastPos.x >= 0) {
                                float dist = getdist(lastPos, mousePos);
                                float dist_x = mousePos.x - lastPos.x;
                                float dist_y = mousePos.y - lastPos.y;
                                float interval_x = dist_x / dist * 5.0f;
                                float interval_y = dist_y / dist * 5.0f;
                                if (dist > minmove) {
                                    int step = static_cast<int>(dist / 5.0f);
                                    for (int i = 0; i <= step; i++) {
                                        float k = static_cast<float> (i) / step;
                                        float pos_x = lastPos.x + dist_x * k;
                                        float pos_y = lastPos.y + dist_y * k;
                                        int x = static_cast<int>(pos_x / 10);
                                        int y = static_cast<int>(pos_y / 10);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (!pixels[x][y].is_used) {
                                                pixels[x][y].is_used = true;
                                                pixels[x][y].color = GetCurrentColor();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    lastPos = mousePos;
                }
                else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && !pixels[mousePos.x / 10][mousePos.y / 10].is_used /*&& !is_color_equal(GetCurrentColor(),{ 153,204,255,255 })*/) {
                    if (iswall(GetCurrentColor())) {
                        int dx[13] = { 0,0,0,1,-1,1,-1,1,-1,2,-2,0,0 };
                        int dy[13] = { 0,1,-1,0,0,1,-1,-1,1,0,0,2,-2 };
                        for (int i = 0; i < 13; i++) {
                            int x = static_cast<int>(mousePos.x / 10 + dx[i]);
                            int y = static_cast<int>(mousePos.y / 10 + dy[i]);

                            // 确保在边界内
                            if (isvalid(x, y)) {
                                if (!pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetCurrentColor();
                                }
                            }
                        }
                        if (lastPos.x >= 0) {
                            float dist = getdist(lastPos, mousePos);
                            float dist_x = mousePos.x - lastPos.x;
                            float dist_y = mousePos.y - lastPos.y;
                            float interval_x = dist_x / dist * 5.0f;
                            float interval_y = dist_y / dist * 5.0f;
                            if (dist > minmove) {
                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                    int dx[13] = { 0,0,0,1,-1,1,-1,1,-1,2,-2,0,0 };
                                    int dy[13] = { 0,1,-1,0,0,1,-1,-1,1,0,0,2,-2 };
                                    for (int i = 0; i < 13; i++) {
                                        int x = static_cast<int>(pos_x / 10 + dx[i]);
                                        int y = static_cast<int>(pos_y / 10 + dy[i]);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (!pixels[x][y].is_used) {
                                                pixels[x][y].is_used = true;
                                                pixels[x][y].color = GetCurrentColor();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        lastPos = mousePos;
                    }
                    else if (iswood(GetCurrentColor()) || isice(GetCurrentColor())) {
                        for (int i = -1; i <= 1; i++) {
                            for (int j = -1; j <= 1; j++) {
                                int x = static_cast<int>(mousePos.x / 10 + i);
                                int y = static_cast<int>(mousePos.y / 10 + j);

                                // 确保在边界内
                                if (isvalid(x, y)) {
                                    if (!pixels[x][y].is_used) {
                                        pixels[x][y].is_used = true;
                                        pixels[x][y].color = GetCurrentColor();
                                    }
                                }
                            }
                        }
                        if (lastPos.x >= 0) {
                            float dist = getdist(lastPos, mousePos);
                            float dist_x = mousePos.x - lastPos.x;
                            float dist_y = mousePos.y - lastPos.y;
                            float interval_x = dist_x / dist * 5.0f;
                            float interval_y = dist_y / dist * 5.0f;
                            if (dist > minmove) {
                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                    for (int i = -1; i <= 1; i++) {
                                        for (int j = -1; j <= 1; j++) {
                                            int x = static_cast<int>(pos_x / 10 + i);
                                            int y = static_cast<int>(pos_y / 10 + j);

                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = GetCurrentColor();
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        lastPos = mousePos;
                    }
                    else if (isfire(GetCurrentColor())) {
                        int dx[4] = { 0,1,-1,0 };
                        int dy[4] = { 1,1,1,2 };
                        for (int i = 0; i < 4; i++) {
                            int x = static_cast<int>(mousePos.x / 10 + dx[i]);
                            int y = static_cast<int>(mousePos.y / 10 + dy[i]);

                            // 确保在边界内
                            if (isvalid(x, y) && !pixels[x][y].is_used) {
                                pixels[x][y].is_used = true;
                                pixels[x][y].color = GetRandomFire();
                            }
                        }
                        for (int i = 0; i < 6; i++) {
                            for (int j = -2 + i / 2; j <= 2 - i / 2; j++) {
                                int x = static_cast<int>(mousePos.x / 10 + j);
                                int y = static_cast<int>(mousePos.y / 10 - i);
                                if (isvalid(x, y) && !pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetRandomFire();
                                }
                            }
                        }
                    }
                    else if ((iswind(GetCurrentColor()))) {
                        for (int i = -2; i <= 2; i++) {
                            for (int j = -2; j <= 2; j++) {
                                int x = static_cast<int>(mousePos.x / 10 + j);
                                int y = static_cast<int>(mousePos.y / 10 - i);
                                // 确保在边界内
                                if (isvalid(x, y)) {
                                    if (!pixels[x][y].is_used) {
                                        pixels[x][y].is_used = true;
                                        pixels[x][y].color = GetCurrentColor();
                                    }
                                }
                                if (lastPos.x >= 0) {
                                    float dist = getdist(lastPos, mousePos);
                                    float dist_x = mousePos.x - lastPos.x;
                                    float dist_y = mousePos.y - lastPos.y;
                                    if (dist > minmove) {
                                        int step = static_cast<int>(dist / 5.0f);
                                        for (int i = 0; i <= step; i++) {
                                            float k = static_cast<float> (i) / step;
                                            float pos_x = lastPos.x + dist_x * k;
                                            float pos_y = lastPos.y + dist_y * k;
                                            for (int i = -2; i <= 2; i++) {
                                                for (int j = -2; j <= 2; j++) {
                                                    int x = static_cast<int>(pos_x / 10 + i);
                                                    int y = static_cast<int>(pos_y / 10 + j);
                                                    // 确保在边界内
                                                    if (isvalid(x, y)) {
                                                        if (!pixels[x][y].is_used) {
                                                            pixels[x][y].is_used = true;
                                                            pixels[x][y].color = GetCurrentColor();
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        if (lastwind.x >= 0) {
                            winddir.x = mousePos.x - lastwind.x;
                            winddir.y = mousePos.y - lastwind.y;
                            active = true;
                        }
                        lastwind = mousePos;
                        lastPos = mousePos;
                    }
                    else {
                        for (int i = 0; i < particlesPerClick * 1; i++) {
                            int x = static_cast<int>(RandomFloat(mousePos.x / 10 - 1, mousePos.x / 10 + 1));
                            int y = static_cast<int>(RandomFloat(mousePos.y / 10 + 1, mousePos.y / 10 + 3));

                            // 确保在边界内
                            if (isvalid(x, y)) {
                                if (!pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetCurrentColor();
                                }
                            }
                        }
                    }
                }
                // 鼠标点击生成粒子，粒子是种子，单击下落
                //else if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !pixels[mousePos.x/10][mousePos.y/10].is_used && is_color_equal(GetCurrentColor(),{ 153,204,255,255 })){
                //    for (int i = 0; i < particlesPerClick / 2 + 1; i++) {
                //        int x = static_cast<int>(RandomFloat(mousePos.x / 10 - 1,mousePos.x / 10 + 1));
                //        int y = static_cast<int>(RandomFloat(mousePos.y / 10 + 1,mousePos.y / 10 + 3));

                //        // 确保在边界内
                //        if (isvalid(x,y)) {
                //            if(!pixels[x][y].is_used){
                //                pixels[x][y].is_used = true;
                //                pixels[x][y].color = GetCurrentColor();
                //            }
                //        }
                //    }
                //}
            }

            else if (size == LARGE) {
                if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                    lastPos = { -1,-1 };
                    lastwind = { -1,-1 };
                }
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && isempty(GetCurrentColor())) {
                    int x = static_cast<int>(mousePos.x / 10);
                    int y = static_cast<int>(mousePos.y / 10);
                    int newx, newy;
                    for (int i = -3; i <= 3; i++) {
                        for (int j = -3; j <= 3; j++) {
                            newx = x + i;
                            newy = y + j;
                            // 确保在边界内
                            if (isvalid(newx, newy)) {
                                if (pixels[newx][newy].is_used) {
                                    pixels[newx][newy].is_used = false;
                                    pixels[newx][newy].color = GetCurrentColor();
                                }
                            }
                        }
                    }
                    if (lastPos.x >= 0) {
                        float dist = getdist(lastPos, mousePos);
                        float dist_x = mousePos.x - lastPos.x;
                        float dist_y = mousePos.y - lastPos.y;
                        float interval_x = dist_x / dist * 5.0f;
                        float interval_y = dist_y / dist * 5.0f;
                        if (dist > minmove) {
                            //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                            for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                for (int i = -3; i <= 3; i++) {
                                    for (int j = -3; j <= 3; j++) {
                                        int x = static_cast<int>(pos_x / 10 + i);
                                        int y = static_cast<int>(pos_y / 10 + j);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (pixels[x][y].is_used) {
                                                pixels[x][y].is_used = false;
                                                pixels[x][y].color = GetCurrentColor();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    lastPos = mousePos;
                }
                else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && isgas(GetCurrentColor())) {
                    for (int i = -5; i <= 5; i++) {
                        for (int j = -5 + abs(i); j <= 5 - abs(i); j++) {
                            int x = static_cast<int>(mousePos.x / 10 + j);
                            int y = static_cast<int>(mousePos.y / 10 - i);
                            // 确保在边界内
                            if (isvalid(x, y)) {
                                if (!pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetCurrentColor();
                                }
                            }
                            if (lastPos.x >= 0) {
                                float dist = getdist(lastPos, mousePos);
                                float dist_x = mousePos.x - lastPos.x;
                                float dist_y = mousePos.y - lastPos.y;
                                float interval_x = dist_x / dist * 5.0f;
                                float interval_y = dist_y / dist * 5.0f;
                                if (dist > minmove) {
                                    int step = static_cast<int>(dist / 5.0f);
                                    for (int i = 0; i <= step; i++) {
                                        float k = static_cast<float> (i) / step;
                                        float pos_x = lastPos.x + dist_x * k;
                                        float pos_y = lastPos.y + dist_y * k;
                                        int x = static_cast<int>(pos_x / 10);
                                        int y = static_cast<int>(pos_y / 10);

                                        // 确保在边界内
                                        if (isvalid(x, y)) {
                                            if (!pixels[x][y].is_used) {
                                                pixels[x][y].is_used = true;
                                                pixels[x][y].color = GetCurrentColor();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    lastPos = mousePos;
                }
                else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && !pixels[mousePos.x / 10][mousePos.y / 10].is_used /*&& !is_color_equal(GetCurrentColor(),{ 153,204,255,255 })*/) {
                    if (iswall(GetCurrentColor())) {
                        for (int i = -3; i <= 3; i++) {
                            for (int j = -3 + abs(i); j <= 3 - abs(i); j++) {
                                int x = static_cast<int>(mousePos.x / 10 + i);
                                int y = static_cast<int>(mousePos.y / 10 + j);

                                // 确保在边界内
                                if (isvalid(x, y)) {
                                    if (!pixels[x][y].is_used) {
                                        pixels[x][y].is_used = true;
                                        pixels[x][y].color = GetCurrentColor();
                                    }
                                }
                            }
                        }
                        if (lastPos.x >= 0) {
                            float dist = getdist(lastPos, mousePos);
                            float dist_x = mousePos.x - lastPos.x;
                            float dist_y = mousePos.y - lastPos.y;
                            float interval_x = dist_x / dist * 5.0f;
                            float interval_y = dist_y / dist * 5.0f;
                            if (dist > minmove) {
                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                    for (int i = -3; i <= 3; i++) {
                                        for (int j = -3 + abs(i); j <= 3 - abs(i); j++) {
                                            int x = static_cast<int>(pos_x / 10 + i);
                                            int y = static_cast<int>(pos_y / 10 + j);

                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = GetCurrentColor();
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        lastPos = mousePos;
                    }
                    else if (iswood(GetCurrentColor()) || isice(GetCurrentColor())) {
                        for (int i = -2; i <= 2; i++) {
                            for (int j = -2; j <= 2; j++) {
                                int x = static_cast<int>(mousePos.x / 10 + i);
                                int y = static_cast<int>(mousePos.y / 10 + j);

                                // 确保在边界内
                                if (isvalid(x, y)) {
                                    if (!pixels[x][y].is_used) {
                                        pixels[x][y].is_used = true;
                                        pixels[x][y].color = GetCurrentColor();
                                    }
                                }
                            }
                        }
                        if (lastPos.x >= 0) {
                            float dist = getdist(lastPos, mousePos);
                            float dist_x = mousePos.x - lastPos.x;
                            float dist_y = mousePos.y - lastPos.y;
                            float interval_x = dist_x / dist * 5.0f;
                            float interval_y = dist_y / dist * 5.0f;
                            if (dist > minmove) {
                                //注意下面for循环的判断，需要用数学知识解释比较大小，不好理解！！！
                                for (float pos_x = lastPos.x, pos_y = lastPos.y; dist_x / abs(dist_x) * pos_x < dist_x / abs(dist_x) * mousePos.x, dist_y / abs(dist_y) * pos_y < dist_y / abs(dist_y) * mousePos.y; pos_x += interval_x, pos_y += interval_y) {
                                    for (int i = -2; i <= 2; i++) {
                                        for (int j = -2; j <= 2; j++) {
                                            int x = static_cast<int>(pos_x / 10 + i);
                                            int y = static_cast<int>(pos_y / 10 + j);

                                            // 确保在边界内
                                            if (isvalid(x, y)) {
                                                if (!pixels[x][y].is_used) {
                                                    pixels[x][y].is_used = true;
                                                    pixels[x][y].color = GetCurrentColor();
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        lastPos = mousePos;
                    }
                    else if (isfire(GetCurrentColor())) {
                        for (int i = -4; i < 0; i++) {
                            for (int j = -4 - i; j <= 4 + i; j++) {
                                int x = static_cast<int>(mousePos.x / 10 + j);
                                int y = static_cast<int>(mousePos.y / 10 - i);

                                // 确保在边界内
                                if (isvalid(x, y)) {
                                    if (!pixels[x][y].is_used) {
                                        pixels[x][y].is_used = true;
                                        pixels[x][y].color = GetRandomFire();
                                    }
                                }
                            }
                        }
                        for (int i = 0; i < 10; i++) {
                            for (int j = -4 + i / 2; j <= 4 - i / 2; j++) {
                                int x = static_cast<int>(mousePos.x / 10 + j);
                                int y = static_cast<int>(mousePos.y / 10 - i);
                                if (isvalid(x, y) && !pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetRandomFire();
                                }
                            }
                        }
                    }
                    else if ((iswind(GetCurrentColor()))) {
                        for (int i = -3; i <= 3; i++) {
                            for (int j = -3; j <= 3; j++) {
                                int x = static_cast<int>(mousePos.x / 10 + j);
                                int y = static_cast<int>(mousePos.y / 10 - i);
                                // 确保在边界内
                                if (isvalid(x, y)) {
                                    if (!pixels[x][y].is_used) {
                                        pixels[x][y].is_used = true;
                                        pixels[x][y].color = GetCurrentColor();
                                    }
                                }
                                if (lastPos.x >= 0) {
                                    float dist = getdist(lastPos, mousePos);
                                    float dist_x = mousePos.x - lastPos.x;
                                    float dist_y = mousePos.y - lastPos.y;
                                    if (dist > minmove) {
                                        int step = static_cast<int>(dist / 5.0f);
                                        for (int i = 0; i <= step; i++) {
                                            float k = static_cast<float> (i) / step;
                                            float pos_x = lastPos.x + dist_x * k;
                                            float pos_y = lastPos.y + dist_y * k;
                                            for (int i = -3; i <= 3; i++) {
                                                for (int j = -3; j <= 3; j++) {
                                                    int x = static_cast<int>(pos_x / 10 + i);
                                                    int y = static_cast<int>(pos_y / 10 + j);
                                                    // 确保在边界内
                                                    if (isvalid(x, y)) {
                                                        if (!pixels[x][y].is_used) {
                                                            pixels[x][y].is_used = true;
                                                            pixels[x][y].color = GetCurrentColor();
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        if (lastwind.x >= 0) {
                            winddir.x = mousePos.x - lastwind.x;
                            winddir.y = mousePos.y - lastwind.y;
                            active = true;
                        }
                        lastwind = mousePos;
                        lastPos = mousePos;
                    }
                    else {
                        for (int i = 0; i < particlesPerClick * 3; i++) {
                            int x = static_cast<int>(RandomFloat(mousePos.x / 10 - 3, mousePos.x / 10 + 3));
                            int y = static_cast<int>(RandomFloat(mousePos.y / 10 + 1, mousePos.y / 10 + 4));

                            // 确保在边界内
                            if (isvalid(x, y)) {
                                if (!pixels[x][y].is_used) {
                                    pixels[x][y].is_used = true;
                                    pixels[x][y].color = GetCurrentColor();
                                }
                            }
                        }
                    }
                }
                // 鼠标点击生成粒子，粒子是种子，单击下落
                //else if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !pixels[mousePos.x/10][mousePos.y/10].is_used && is_color_equal(GetCurrentColor(),{ 153,204,255,255 })){
                //    for (int i = 0; i < particlesPerClick * 3; i++) {
                //        int x = static_cast<int>(RandomFloat(mousePos.x / 10 - 3,mousePos.x / 10 + 3));
                //        int y = static_cast<int>(RandomFloat(mousePos.y / 10 + 1,mousePos.y / 10 + 4));

                //        // 确保在边界内
                //        if (isvalid(x,y)) {
                //            if(!pixels[x][y].is_used){
                //                pixels[x][y].is_used = true;
                //                pixels[x][y].color = GetCurrentColor();
                //            }
                //        }
                //    }
                //}
            }
        }
        // 空格键清空所有像素
        if (IsKeyPressed(KEY_SPACE)) {
            for (int x = 0; x < screenWidth / 10 + 5; x++) {
                for (int y = 0; y < screenHeight / 10 + 5; y++) {
                    pixels[x][y].is_used = false;
                    pixels[x][y].color = { 0, 0, 0, 0 };
                }
            }
        }

        // F1键切换调试信息显示
        if (IsKeyPressed(KEY_F1)) {
            showDebug = !showDebug;
        }

        if (!is_visiting) {
            // 更新所有像素 - 改进的沙子物理
            // 从下往上，从左往右遍历
            Process_Pixel_1();

            // 浇水生长叶子和花
            Process_Pixel_2();

            // 种子生长树叶系统
            Process_Pixel_3();

            //火烧树叶/天然气
            Process_Pixel_4();

            // 火烧木头：不同点在于燃烧速率的控制--可能没烧掉
            Process_Pixel_5();

            // 火烧冰
            Process_Pixel_6();

            // 岩浆遇水生成石头
            // 定义黑曜石颜色
            Process_Pixel_7();

            //天然气的热运动
            Process_Pixel_8();

            //火烧石油
            Process_Pixel_9();

            //烟雾效果
            Process_Pixel_10();

            // 烟雾上升和消散
            Process_Pixel_11();

            //水遇冰结冰
            Process_Pixel_12();

            //风的吹动
            Process_Pixel_13();
        }
        // 开始绘制
        BeginDrawing();

        // 绘制背景
        //for (int y = 0; y < screenHeight; y++) {
            /*float t = static_cast<float>(y) / screenHeight;
            Color bgColor = {
                static_cast<unsigned char>(bgTop.r * (1 - t) + bgBottom.r * t),
                static_cast<unsigned char>(bgTop.g * (1 - t) + bgBottom.g * t),
                static_cast<unsigned char>(bgTop.b * (1 - t) + bgBottom.b * t),
                255
            };*/
            //DrawRectangle(0, y, screenWidth, 1, bgColor);
        DrawRectangle(0, 0, screenWidth, screenHeight, { 158,216,255,255 });
        // DrawRectangle(0,y,screenWidth,1,{255,255,255,255});
    //}

    // 绘制右侧白边
        {
            Color bgColor = { 255, 255, 255, 255 };
            DrawRectangle(screenWidth, 0, 400, screenHeight, bgColor);
        }

        GuiSetStyle(DEFAULT, TEXT_SIZE, 40);  // 设置字体大小

        if (GuiButton(Rectangle{ 1650, 20, 80, 60 }, "S")) {
            size = SMALL;
            std::cout << "Small Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1750, 20, 80, 60 }, "M")) {
            size = MODERATE;
            std::cout << "Moderate Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1850, 20, 80, 60 }, "L")) {
            size = LARGE;
            std::cout << "Large Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1650, 100, 125, 75 }, "Sand")) {
            CurrentColor = Color{ 250,235,215,255 };
            std::cout << "Sand Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 100, 125, 75 }, "Water")) {
            CurrentColor = Color{ 88,195,224,255 };
            std::cout << "Water Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1650, 200, 125, 75 }, "Seed")) {
            CurrentColor = Color{ 153,204,255,255 };
            std::cout << "Seed Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 200, 125, 75 }, "Stone")) {
            CurrentColor = Color{ 211,211,211,255 };
            std::cout << "Stone Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1650, 300, 125, 75 }, "Wall")) {
            CurrentColor = Color{ 71,71,71,255 };
            std::cout << "Wall Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 300, 125, 75 }, "Wood")) {
            CurrentColor = Color{ 106,88,79,255 };
            std::cout << "Wood Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1650, 400, 125, 75 }, "Fire")) {
            CurrentColor = GetRandomFire();
            std::cout << "Fire Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 400, 125, 75 }, "Ice")) {
            CurrentColor = Color{ 158, 184, 237, 255 };
            std::cout << "Ice Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1650, 500, 125, 75 }, "Lava")) {
            CurrentColor = GetRandomLava();
            std::cout << "Lava Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 500, 125, 75 }, "Empty")) {
            CurrentColor = { 0,0,0,0 };
            std::cout << "Empty Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1650, 600, 125, 75 }, "Gas")) {
            CurrentColor = { 255,255,255,255 };
            std::cout << "Gas Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 600, 125, 75 }, "Oil")) {
            CurrentColor = { 0,0,0,255 };
            std::cout << "Oil Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1650, 700, 125, 75 }, "Wind")) {
            CurrentColor = { 220,245,255,200 };
            std::cout << "Wind Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 900, 125, 75 }, "Save")) {
            Canvas canvas1(pixels);
            canvas1.SaveToFile(username + ".SeedRiseCanvas");
            CaptureCurrentWindow(username + ".bmp");
            std::cout << "Save Button clicked!" << std::endl;
        }

        if (GuiButton(Rectangle{ 1805, 1000, 125, 75 }, "Load")) {
            Canvas canvas1(username + ".SeedRiseCanvas");
            pixels = canvas1.LoadFromFile();
            std::cout << "Load Button clicked!" << std::endl;
        }

        bool Exit_Flag = false;
        if (GuiButton(Rectangle{ 1805, 1100, 125, 75 }, "Main")) {
            std::cout << "Main Button clicked!" << std::endl;
            Exit_Flag = true;
        }

        // 替换原来的绘制所有像素部分
        for (int x = 0; x < screenWidth / 10; x++) {
            for (int y = 0; y < screenHeight / 10; y++) {
                if (pixels[x][y].is_used) {
                    Color cellColor = pixels[x][y].color;

                    // 检查是否是树叶颜色（绿色系）
                    bool isLeaf = isleaf(cellColor);

                    if (isLeaf) {
                        // 叶子：绘制为离散的像素点
                        // 为每个叶子格子生成固定的像素点分布模式
                        int patternSeed = (x * 37 + y * 23) % 100; // 使用位置生成固定种子
                        DrawRectangle(x * 10, y * 10, 10, 10, cellColor);
                        // 基于固定种子决定绘制哪些像素点
                        //for (int py = 0; py < 10; py++) {
                        //    for (int px = 0; px < 10; px++) {
                        //        // 使用固定的规则决定是否绘制这个像素
                        //        // 这样可以保证每帧绘制相同的像素点，避免闪烁
                        //        int pixelIndex = py * 10 + px;
                        //        int patternValue = (patternSeed + pixelIndex * 17) % 100;
                        //        
                        //        // 大约绘制3/4的像素点，形成离散效果
                        //        if (patternValue < 75) {
                        //            int drawX = x * 10 + px;
                        //            int drawY = y * 10 + py;
                        //            
                        //            if (drawX < screenWidth && drawY < screenHeight) {
                        //                // 使用存储的固定颜色，不随机变化
                        //                DrawPixel(drawX, drawY, cellColor);
                        //            }
                        //        }
                        //    }
                        //}

                        // 可选：添加少量固定的散点，增强叶子效果
                        if ((x + y) % 4 == 0) { // 每4个格子添加一些散点
                            for (int i = 0; i < 3; i++) {
                                int offsetX = ((patternSeed + i * 13) % 7) - 3;
                                int offsetY = ((patternSeed + i * 19) % 7) - 3;
                                int drawX = x * 10 + 5 + offsetX;
                                int drawY = y * 10 + 5 + offsetY;

                                if (drawX >= 0 && drawX < screenWidth &&
                                    drawY >= 0 && drawY < screenHeight) {
                                    DrawPixel(drawX, drawY, cellColor);
                                }
                            }
                        }
                    }
                    else if (isfire(cellColor)) {
                        DrawRectangle(x * 10, y * 10, 10, 10, GetRandomFire());
                        /*for (int dx = 0; dx < 10; dx++) {
                            for (int dy = 0; dy < 10; dy++) {
                                int px = x * 10 + dx;
                                int py = y * 10 + dy;
                                if (px < screenWidth && py < screenHeight) {
                                    DrawPixel(px, py, GetRandomFire());
                                }
                            }
                        }*/
                    }
                    else if (issmoke(cellColor)) {
                        DrawRectangle(x * 10, y * 10, 10, 10, GetRandomSmoke());
                        /*for (int dx = 0; dx < 10; dx++) {
                            for (int dy = 0; dy < 10; dy++) {
                                int px = x * 10 + dx;
                                int py = y * 10 + dy;
                                if (px < screenWidth && py < screenHeight) {
                                    DrawPixel(px, py, GetRandomSmoke());
                                }
                            }
                        }*/
                    }
                    else {
                        // 其他材质：正常绘制10×10方块
                        DrawRectangle(x * 10, y * 10, 10, 10, cellColor);

                        /*for (int dx = 0; dx < 10; dx++) {
                            for (int dy = 0; dy < 10; dy++) {
                                int px = x * 10 + dx;
                                int py = y * 10 + dy;
                                if (px < screenWidth && py < screenHeight) {
                                    DrawPixel(px, py, cellColor);
                                }
                            }
                        }*/
                    }
                }
            }
        }

        // 计算已使用的像素数量
        int pixelCount = 0;
        for (int x = 0; x < screenWidth / 10; x++) {
            for (int y = 0; y < screenHeight / 10; y++) {
                if (pixels[x][y].is_used) {
                    pixelCount++;
                }
            }
        }

        // 绘制UI
        DrawRectangle(0, 0, screenWidth, 40, Fade(BLACK, 0.7f));
        DrawTextEx(chineseFont, "Pixel Sand Simulation", Vector2{ 10, 10 }, 25, 3, WHITE);
        DrawTextEx(chineseFont, TextFormat("Pixel Count: %d", pixelCount), Vector2{ 750, 10 }, 25, 3, GREEN);

        // 绘制操作说明
        DrawTextEx(chineseFont, "Left Click: Add Pixel | Space: Clear All | F1: Toggle Info",
            Vector2{ 10, screenHeight - 60 }, 20, 3, LIGHTGRAY);
        
        //Message Debug
        DrawTextEx(chineseFont, TextFormat("Message Received: %d", receive_messages),
            Vector2{ 1000, 10 }, 20, 3, WHITE);
        DrawTextEx(chineseFont, TextFormat("Message Sent: %d", sent_messages),
            Vector2{ 1300, 10 }, 20, 3, WHITE);

        // 绘制调试信息
        if (showDebug) {
            DrawRectangle(10, 50, 360, 160, Fade(BLACK, 0.5f));
            DrawTextEx(chineseFont, "Information:", Vector2{ 20, 60 }, 25, 3, WHITE);
            DrawTextEx(chineseFont, TextFormat("FPS: %d", GetFPS()), Vector2{ 30, 85 }, 25, 3, GREEN);
            DrawTextEx(chineseFont, TextFormat("Mouse: (%.0f, %.0f)", mousePos.x, mousePos.y), Vector2{ 30, 110 }, 25, 3, SKYBLUE);
            DrawTextEx(chineseFont, TextFormat("Grid: (%d, %d)",
                static_cast<int>(mousePos.x / 10), static_cast<int>(mousePos.y / 10)), Vector2{ 30, 135 }, 25, 3, ORANGE);
            DrawTextEx(chineseFont, TextFormat("Total Cells: %d", screenWidth / 10 * screenHeight / 10), Vector2{ 30, 160 }, 25, 3, YELLOW);
        }

        // 绘制鼠标位置提示
        int gridX = static_cast<int>(mousePos.x / 10);
        int gridY = static_cast<int>(mousePos.y / 10);
        DrawRectangleLines(gridX * 10, gridY * 10, 10, 10, Fade(WHITE, 0.5f));
        //DrawTextEx(chineseFont, "Click to add", Vector2{ mousePos.x - 40, mousePos.y - 40 }, 16, 0, WHITE);

        EndDrawing();

        if (Exit_Flag) break;
    }

    // 清理并关闭窗口
    if (chineseFont.texture.id != 0 && chineseFont.texture.id != GetFontDefault().texture.id) {
        UnloadFont(chineseFont);
    }
    CloseWindow();
    client.CloseAll();
    return 0;
}