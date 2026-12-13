#pragma once

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <mutex>
#include <chrono>
#include <future>
#include <string>

class App;

class Gui {
public:
    bool Init(App* app);
    void Shutdown();
    void imguiDraw();
    void sdlDraw();

    ~Gui() {
        Shutdown();
    }

    SDL_Texture* texture = nullptr;

private:
    void ImguiMainWindow();
    void rightChildWindow_0();
    void rightChildWindow_1();
    void rightChildWindow_2();
    void rightChildWindow_3();

    struct AsyncState {
        std::future<std::string> future;
        bool pending = false;
        std::string result;
        std::mutex mtx;
    };
    AsyncState g_async;
    char g_inputBuf[1024] = "";

    App* app_ = nullptr;
};