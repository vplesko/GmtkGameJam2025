#include <algorithm>
#include <array>
#include <cassert>
#define _USE_MATH_DEFINES
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <queue>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "SDL.h"
#include "SDL_image.h"
#include "SDL_ttf.h"
#include "SDL_mixer.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"

#include "util.h"
#include "util_math.h"
#include "util_types.h"
#include "util_rand.h"
#include "util_imgui.h"
#include "util_sdl.h"
#include "constants.h"
#include "resources.h"
#include "coords.h"
#include "elem.h"
#include "state.h"
#include "brush.h"
#include "save.h"
#include "input.h"
#include "update.h"
#include "render.h"

struct GameLoopData {
    SdlRendererPtr renderer;

    Resources resources;
    Input input;
    std::unique_ptr<State> state;
    Timer timer;
};

bool oneIteration(GameLoopData &data) {
    bool quit = false;

    // input

    data.input.reset();

    SDL_Event e;
    while (SDL_PollEvent(&e) != 0) {
        ImGui_ImplSDL2_ProcessEvent(&e);

        if (e.type == SDL_QUIT) {
            quit = true;
        } else if (e.type == SDL_KEYDOWN && e.key.repeat == 0) {
            if (e.key.keysym.sym == SDLK_ESCAPE) {
                data.input.quit = true;
            } else if (e.key.keysym.sym == SDLK_SPACE) {
                data.input.pauseToggle = true;
            } else if (e.key.keysym.sym == SDLK_F5) {
                data.input.quickSave = true;
            } else if (e.key.keysym.sym == SDLK_F8) {
                data.input.quickLoad = true;
            } else if (e.key.keysym.sym == SDLK_UP ||
                e.key.keysym.sym == SDLK_KP_PLUS ||
                e.key.keysym.sym == SDLK_w) {
                data.input.brushSizeInc = true;
            } else if (e.key.keysym.sym == SDLK_DOWN ||
                e.key.keysym.sym == SDLK_KP_MINUS ||
                e.key.keysym.sym == SDLK_s) {
                data.input.brushSizeDec = true;
            } else if (e.key.keysym.sym == SDLK_LEFT ||
                e.key.keysym.sym == SDLK_a) {
                data.input.brushElemPrev = true;
            } else if (e.key.keysym.sym == SDLK_RIGHT ||
                e.key.keysym.sym == SDLK_d) {
                data.input.brushElemNext = true;
            }
        } else if (e.type == SDL_MOUSEWHEEL &&
                !ImGui::GetIO().WantCaptureMouse) {
            if (e.wheel.y > 0) {
                data.input.brushSizeInc = true;
            } else if (e.wheel.y < 0) {
                data.input.brushSizeDec = true;
            }
        }
    }

    // update

    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    preUpdates(*data.state, data.resources);

    handleInput(*data.state, data.input);

    double deltaTime = data.timer.restart();
    while (deltaTime > 0) {
        float iterDeltaTime = std::min((float)deltaTime, MAX_DELTA_TIME);
        update(*data.state, data.resources, data.input, iterDeltaTime);

        deltaTime -= iterDeltaTime;
    }

    postUpdates(*data.state);

    if (data.state->shouldQuit()) {
        quit = true;
    }

    // render

    SDL_SetRenderDrawColor(data.renderer.get(), 0, 0, 0, 0xff);
    SDL_RenderClear(data.renderer.get());

    render(data.renderer.get(), data.resources, *data.state);

    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(
        ImGui::GetDrawData(), data.renderer.get());

    SDL_RenderPresent(data.renderer.get());

    return !quit;
}

#ifdef __EMSCRIPTEN__
void oneIterationEmscripten(void *data) {
    if (!oneIteration(*reinterpret_cast<GameLoopData*>(data))) {
        emscripten_force_exit(0);
    }
}
#endif

int main(int /*argc*/, char */*argv*/[]) {
    if (SDL_Init(
            SDL_INIT_TIMER |
            SDL_INIT_AUDIO |
            SDL_INIT_VIDEO |
            SDL_INIT_EVENTS) != 0) {
        logSdlError(SDL_GetError());
        return 1;
    }
    SdlQuitDefer sdlQuitDefer;

    int sdlImgInitFlags = IMG_INIT_PNG;
    if ((IMG_Init(sdlImgInitFlags) & sdlImgInitFlags) != sdlImgInitFlags) {
        logSdlError(IMG_GetError());
        return 1;
    }
    SdlImgQuitDefer sdlImgQuitDefer;

    if (TTF_Init() != 0) {
        logSdlError(TTF_GetError());
        return 1;
    }
    SdlTtfQuitDefer sdlTtfQuitDefer;

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) != 0) {
        puts(Mix_GetError());
        return EXIT_FAILURE;
    }
    SdlMixQuitDefer sdlMixQuitDefer;

    Uint32 windowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS;
    SdlWindowPtr window(SDL_CreateWindow("Cycles of Nature",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        SCREEN_W, SCREEN_H,
        windowFlags));
    if (window == nullptr) {
        logSdlError(SDL_GetError());
        return 1;
    }

    //SDL_ShowCursor(SDL_DISABLE);
    SDL_SetWindowGrab(window.get(), SDL_TRUE);

    seedRand();

    GameLoopData loopData;

    loopData.renderer = SdlRendererPtr(
        SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_PRESENTVSYNC));
    if (loopData.renderer == nullptr) {
        logSdlError(SDL_GetError());
        return 1;
    }

    if (!init(loopData.resources, loopData.renderer.get())) {
        return 1;
    }

    loopData.state = std::make_unique<State>();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForSDLRenderer(window.get(), loopData.renderer.get());
    ImGui_ImplSDLRenderer2_Init(loopData.renderer.get());
    ImguiSdl2RendererCleanupDefer imguiSdl2RendererCleanupDefer;

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(oneIterationEmscripten, &loopData, 0, true);
#else
    while (true) {
        if (!oneIteration(loopData)) break;
    }
#endif

    return 0;
}
