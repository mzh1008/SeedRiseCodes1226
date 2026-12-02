#pragma once

#include<raylib.h>
#include<iostream>
#include<vector>

// ÏñËØ½á¹¹Ìå
struct Pixel {
    bool is_used = false;
    Color color = { 0,0,0,0 };
};

class Canvas {
private:
    std::vector<std::vector<Pixel>> pixels;

public:
    Canvas(std::vector<std::vector<Pixel>> new_pixels) : pixels(new_pixels) {}
    Canvas(std::string path);
    bool SaveToFile(std::string path);
    std::vector<std::vector<Pixel>> LoadFromFile();
};


void Receive_sync_canvas(void(*pfunc)(void));

void Send_sync_canvas(std::string IP);