constexpr std::array ADJ_OFF_ALL = {
    Vec2i(-1, -1),
    Vec2i(-1, +0),
    Vec2i(-1, +1),
    Vec2i(+0, -1),
    Vec2i(+0, +1),
    Vec2i(+1, -1),
    Vec2i(+1, +0),
    Vec2i(+1, +1),
};
constexpr std::array ADJ_OFF_CARD = {
    Vec2i(-1, +0),
    Vec2i(+0, -1),
    Vec2i(+0, +1),
    Vec2i(+1, +0),
};

int screenToGridX(int x) {
    return x / GRID_TILE_W;
}

int screenToGridY(int y) {
    return y / GRID_TILE_H;
}

Vec2i screenToGrid(Vec2i v) {
    return {screenToGridX(v.x), screenToGridY(v.y)};
}

int gridToScreenX(int x) {
    return x * GRID_TILE_W;
}

int gridToScreenY(int y) {
    return y * GRID_TILE_H;
}

Vec2i gridToScreen(Vec2i v) {
    return {gridToScreenX(v.x), gridToScreenY(v.y)};
}

SDL_Rect gridToScreen(SDL_Rect v) {
    SDL_Rect rect;
    rect.x = gridToScreenX(v.x);
    rect.y = gridToScreenY(v.y);
    rect.w = v.w * GRID_TILE_W;
    rect.h = v.h * GRID_TILE_H;

    return rect;
}
