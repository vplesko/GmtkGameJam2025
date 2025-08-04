struct SdlQuitDefer {
    SdlQuitDefer() {}

    SdlQuitDefer(const SdlQuitDefer&) = delete;
    void operator=(const SdlQuitDefer&) = delete;

    ~SdlQuitDefer() { SDL_Quit(); }
};

struct SdlImgQuitDefer {
    SdlImgQuitDefer() {}

    SdlImgQuitDefer(const SdlImgQuitDefer&) = delete;
    void operator=(const SdlImgQuitDefer&) = delete;

    ~SdlImgQuitDefer() { IMG_Quit(); }
};

struct SdlTtfQuitDefer {
    SdlTtfQuitDefer() {}

    SdlTtfQuitDefer(const SdlTtfQuitDefer&) = delete;
    void operator=(const SdlTtfQuitDefer&) = delete;

    ~SdlTtfQuitDefer() { TTF_Quit(); }
};

struct SdlMixQuitDefer {
    SdlMixQuitDefer() {}

    SdlMixQuitDefer(const SdlMixQuitDefer&) = delete;
    void operator=(const SdlMixQuitDefer&) = delete;

    ~SdlMixQuitDefer() { Mix_Quit(); }
};

struct SdlWindowCleanup {
    void operator()(SDL_Window *window) { SDL_DestroyWindow(window); }
};
typedef std::unique_ptr<SDL_Window, SdlWindowCleanup> SdlWindowPtr;

struct SdlRendererCleanup {
    void operator()(SDL_Renderer *renderer) { SDL_DestroyRenderer(renderer); }
};
typedef std::unique_ptr<SDL_Renderer, SdlRendererCleanup> SdlRendererPtr;

struct SdlSurfaceCleanup {
    void operator()(SDL_Surface *surface) { SDL_FreeSurface(surface); }
};
typedef std::unique_ptr<SDL_Surface, SdlSurfaceCleanup> SdlSurfacePtr;

struct SdlTextureCleanup {
    void operator()(SDL_Texture *texture) { SDL_DestroyTexture(texture); }
};
typedef std::unique_ptr<SDL_Texture, SdlTextureCleanup> SdlTexturePtr;

struct SdlFontCleanup {
    void operator()(TTF_Font *font) { TTF_CloseFont(font); }
};
typedef std::unique_ptr<TTF_Font, SdlFontCleanup> SdlFontPtr;

struct SdlMusicCleanup {
    void operator()(Mix_Music *music) { Mix_FreeMusic(music); }
};
typedef std::unique_ptr<Mix_Music, SdlMusicCleanup> SdlMusicPtr;

struct SdlChunkCleanup {
    void operator()(Mix_Chunk *chunk) { Mix_FreeChunk(chunk); }
};
typedef std::unique_ptr<Mix_Chunk, SdlChunkCleanup> SdlChunkPtr;

void logSdlError(const char *msg) {
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s\n", msg);
}

SdlSurfacePtr loadSurface(const char *path) {
    SDL_Surface *surface = IMG_Load(path);
    if (surface == nullptr) {
        logSdlError(IMG_GetError());
    }

    return SdlSurfacePtr(surface);
}

SdlSurfacePtr convertSurfaceFormat(
    SdlSurfacePtr surface, const SDL_PixelFormat &format) {
    if (surface == nullptr) {
        return nullptr;
    }

    SdlSurfacePtr optim(SDL_ConvertSurface(surface.get(), &format, 0));
    if (optim == nullptr) {
        logSdlError(SDL_GetError());
    }

    return optim;
}

SdlTexturePtr createTexture(SDL_Renderer *renderer, SDL_Surface *surface) {
    if (surface == nullptr) {
        return nullptr;
    }

    SdlTexturePtr texture(SDL_CreateTextureFromSurface(renderer, surface));
    if (texture == nullptr) {
        logSdlError(SDL_GetError());
    }

    return texture;
}

SdlTexturePtr createTexture(
    SDL_Renderer *renderer, const SdlSurfacePtr &surface) {
    return createTexture(renderer, surface.get());
}

SdlTexturePtr createTexture(SDL_Renderer *renderer, const char *path) {
    if (path == nullptr) {
        return nullptr;
    }

    SdlTexturePtr texture(IMG_LoadTexture(renderer, path));
    if (texture == nullptr) {
        logSdlError(SDL_GetError());
    }

    return texture;
}

SdlTexturePtr createTextureMem(
    SDL_Renderer *renderer, const void *data, std::size_t size) {
    if (data == nullptr) {
        return nullptr;
    }

    SdlTexturePtr texture(
        IMG_LoadTexture_RW(renderer, SDL_RWFromConstMem(data, size), 1));
    if (texture == nullptr) {
        logSdlError(SDL_GetError());
    }

    return texture;
}

SDL_Rect calcRenderTextureDstRect(
    SDL_Texture *texture,
    int x, int y,
    std::optional<SDL_Rect> clip = std::nullopt) {
    SDL_Rect rect;
    rect.x = x;
    rect.y = y;
    if (clip.has_value()) {
        rect.w = clip->w;
        rect.h = clip->h;
    } else {
        SDL_QueryTexture(texture, nullptr, nullptr, &rect.w, &rect.h);
    }
    return rect;
}

SDL_FRect calcRenderTextureDstRectF(
    SDL_Texture *texture,
    float x, float y,
    std::optional<SDL_Rect> clip = std::nullopt) {
    SDL_FRect rect;
    rect.x = x;
    rect.y = y;
    if (clip.has_value()) {
        rect.w = (float)clip->w;
        rect.h = (float)clip->h;
    } else {
        int w, h;
        SDL_QueryTexture(texture, nullptr, nullptr, &w, &h);
        rect.w = (float)w;
        rect.h = (float)h;
    }
    return rect;
}

void renderTexture(
    SDL_Renderer *renderer,
    SDL_Texture *texture,
    int x, int y,
    std::optional<SDL_Rect> clip = std::nullopt) {
    SDL_Rect rect = calcRenderTextureDstRect(texture, x, y, clip);

    SDL_Rect *pclip = clip.has_value() ? &*clip : nullptr;
    SDL_RenderCopy(renderer, texture, pclip, &rect);
}

void renderTextureCentered(
    SDL_Renderer *renderer,
    SDL_Texture *texture,
    int x, int y,
    std::optional<SDL_Rect> clip = std::nullopt) {
    SDL_Rect rect = calcRenderTextureDstRect(texture, x, y, clip);
    rect.x -= rect.w / 2;
    rect.y -= rect.h / 2;

    SDL_Rect *pclip = clip.has_value() ? &*clip : nullptr;
    SDL_RenderCopy(renderer, texture, pclip, &rect);
}

void renderTextureCenteredF(
    SDL_Renderer *renderer,
    SDL_Texture *texture,
    float x, float y,
    std::optional<SDL_Rect> clip = std::nullopt) {
    SDL_FRect rect = calcRenderTextureDstRectF(texture, x, y, clip);
    rect.x -= rect.w / 2;
    rect.y -= rect.h / 2;

    SDL_Rect *pclip = clip.has_value() ? &*clip : nullptr;
    SDL_RenderCopyF(renderer, texture, pclip, &rect);
}

void renderTextureEx(
    SDL_Renderer *renderer,
    SDL_Texture *texture,
    int x, int y,
    std::optional<SDL_Rect> clip = std::nullopt,
    double angle = 0.0,
    std::optional<SDL_Point> center = std::nullopt,
    SDL_RendererFlip flip = SDL_FLIP_NONE) {
    SDL_Rect rect = calcRenderTextureDstRect(texture, x, y, clip);

    SDL_Rect *pclip = clip.has_value() ? &*clip : nullptr;
    SDL_Point *pcenter = center.has_value() ? &*center : nullptr;
    SDL_RenderCopyEx(renderer, texture, pclip, &rect, angle, pcenter, flip);
}

SdlTexturePtr createTextureWithText(
    SDL_Renderer *renderer,
    TTF_Font *font,
    const char *text,
    SDL_Color color,
    int *w, int *h) {
    if (renderer == nullptr || font == nullptr) {
        return nullptr;
    }

    SdlSurfacePtr surface(TTF_RenderUTF8_Solid(font, text, color));
    if (surface == nullptr) {
        logSdlError(TTF_GetError());
        return nullptr;
    }

    SdlTexturePtr texture = createTexture(renderer, surface);
    if (texture == nullptr) {
        return nullptr;
    }

    if (w != nullptr) {
        *w = surface->w;
    }
    if (h != nullptr) {
        *h = surface->h;
    }

    return texture;
}

void renderText(
    SDL_Renderer *renderer,
    TTF_Font *font,
    const char *text,
    SDL_Color color,
    int x, int y) {
    int w, h;
    SdlTexturePtr texture =
        createTextureWithText(renderer, font, text, color, &w, &h);
    if (texture == nullptr) {
        return;
    }

    SDL_Rect rect = {x, y, w, h};

    SDL_RenderCopy(renderer, texture.get(), nullptr, &rect);
}

void renderTextCentered(
    SDL_Renderer *renderer,
    TTF_Font *font,
    const char *text,
    SDL_Color color,
    int x, int y) {
    int w, h;
    SdlTexturePtr texture =
        createTextureWithText(renderer, font, text, color, &w, &h);
    if (texture == nullptr) {
        return;
    }

    SDL_Rect rect = {x, y, w, h};
    rect.x -= rect.w / 2;
    rect.y -= rect.h / 2;

    SDL_RenderCopy(renderer, texture.get(), nullptr, &rect);
}

SdlFontPtr createFont(const char *path, int fontSize) {
    SdlFontPtr font(TTF_OpenFont(path, fontSize));
    if (font == nullptr) {
        logSdlError(Mix_GetError());
    }

    return font;
}

SdlMusicPtr createMusic(const char *path) {
    SdlMusicPtr music(Mix_LoadMUS(path));
    if (music == nullptr) {
        logSdlError(Mix_GetError());
    }

    return music;
}

SdlMusicPtr createMusicMem(const void *data, std::size_t size) {
    if (data == nullptr) {
        return nullptr;
    }

    SdlMusicPtr music(Mix_LoadMUS_RW(SDL_RWFromConstMem(data, size), 1));
    if (music == nullptr) {
        logSdlError(Mix_GetError());
    }

    return music;
}

SdlChunkPtr createChunk(const char *path) {
    SdlChunkPtr chunk(Mix_LoadWAV(path));
    if (chunk == nullptr) {
        logSdlError(Mix_GetError());
    }

    return chunk;
}

SdlChunkPtr createChunkMem(const void *data, std::size_t size) {
    if (data == nullptr) {
        return nullptr;
    }

    SdlChunkPtr chunk(Mix_LoadWAV_RW(SDL_RWFromConstMem(data, size), 1));
    if (chunk == nullptr) {
        logSdlError(Mix_GetError());
    }

    return chunk;
}

class Timer {
  public:
    bool isStarted() const { return started; }

    void start() {
        startTime = SDL_GetPerformanceCounter();
        started = true;
    }

    double restart() {
        double elapsed = getSeconds();
        start();
        return elapsed;
    }

    void stop() {
        *this = {};
    }

    double getSeconds() const {
        if (!started) {
            return 0;
        }

        return (SDL_GetPerformanceCounter() - startTime) /
            (double)SDL_GetPerformanceFrequency();
    }

  private:
    Uint64 startTime = 0;
    bool started = false;
};

class EventCounter {
public:
    constexpr EventCounter() {}

    explicit constexpr EventCounter(Uint64 windowMs) {
        window = windowMs * SDL_GetPerformanceFrequency() / 1000;
    }

    void record() {
        events.push(SDL_GetPerformanceCounter());
    }

    size_t value() {
        Uint64 time = SDL_GetPerformanceCounter();
        while (!events.empty() && events.front() + window < time) {
            events.pop();
        }

        return events.size();
    }

private:
    Uint64 window = 0;
    std::queue<Uint64> events;
};
