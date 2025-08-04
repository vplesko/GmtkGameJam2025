void renderGrid(
    SDL_Renderer *renderer,
    const State &state,
    int tilesX, int tilesY,
    bool renderBrush, bool renderMagn) {
    SdlSurfacePtr surface(SDL_CreateRGBSurface(
        0, GRID_W * GRID_TILE_W, GRID_H * GRID_TILE_H, 32, 0, 0, 0, 0));
    assert(surface->format->palette == nullptr);
    assert(!SDL_MUSTLOCK(surface.get()));

    SDL_Rect brushScreenRect =
        gridToScreen(getBrushRect(state.stateUi.brushSize));

    // tiles
    for (int x = 0; x < state.statePlay.tiles.w(); ++x) {
        for (int y = 0; y < state.statePlay.tiles.h(); ++y) {
            Tile tile = tileAtOrOob(state.statePlay.tiles, x, y);
            Color col = getElemColor(tile.elem, tile.colNoise);
            Uint32 fmtCol = SDL_MapRGBA(
                surface->format, col.r, col.g, col.b, col.a);

            SDL_Rect rect;
            rect.x = x * GRID_TILE_W;
            rect.y = y * GRID_TILE_H;
            rect.w = GRID_TILE_W;
            rect.h = GRID_TILE_H;

            SDL_FillRect(surface.get(), &rect, fmtCol);
        }
    }

    // brush
    if (renderBrush) {
        Color col = getElemColor(state.stateUi.brushElem, 0);
        Uint32 fmtCol = SDL_MapRGBA(
            surface->format, col.r, col.g, col.b, col.a);

        SDL_FillRect(surface.get(), &brushScreenRect, fmtCol);
    }

    SdlTexturePtr tex(createTexture(renderer, surface));
    renderTexture(renderer, tex.get(), tilesX, tilesY);

    // magnifier
    if (renderMagn && state.statePlay.tiles.validPos(getCursorTile())) {
        SDL_Rect rectUiMagn = getRectPlayUiMagnifier();

        int cntShownTilesX = rectUiMagn.w / GRID_TILE_W / UI_MAGN;
        int cntShownTilesY = rectUiMagn.h / GRID_TILE_H / UI_MAGN;

        int shownTilesX = getCursorTile().x - (cntShownTilesX - 1) / 2;
        clampInPlace(shownTilesX, 0, GRID_W - cntShownTilesX);
        int shownTilesY = getCursorTile().y - (cntShownTilesY - 1) / 2;
        clampInPlace(shownTilesY, 0, GRID_H - cntShownTilesY);

        SDL_Rect texClip;
        texClip.x = gridToScreenX(shownTilesX);
        texClip.y = gridToScreenY(shownTilesY);
        texClip.w = cntShownTilesX * GRID_TILE_W;
        texClip.h = cntShownTilesY * GRID_TILE_H;

        SDL_RenderCopyEx(renderer, tex.get(), &texClip, &rectUiMagn,
            0, nullptr, SDL_FLIP_NONE);

        int cursorTileInShownX = getCursorTile().x - shownTilesX;
        int cursorTileInShownY = getCursorTile().y - shownTilesY;

        SDL_Rect cursorInMagn;
        cursorInMagn.x =
            rectUiMagn.x + cursorTileInShownX * GRID_TILE_W * UI_MAGN;
        cursorInMagn.y =
            rectUiMagn.y + cursorTileInShownY * GRID_TILE_H * UI_MAGN;
        cursorInMagn.w = GRID_TILE_W * UI_MAGN;
        cursorInMagn.h = GRID_TILE_H * UI_MAGN;

        SDL_SetRenderDrawColor(
            renderer, UI_COL.r, UI_COL.g, UI_COL.b, UI_COL.a
        );
        SDL_RenderDrawRect(renderer, &cursorInMagn);
    }
}

void renderMainMenu(
    SDL_Renderer *renderer,
    const Resources &/*resources*/,
    State &state) {
    renderGrid(
        renderer,
        state,
        (SCREEN_W - GRID_W * GRID_TILE_W) / 2,
        (SCREEN_H - GRID_H * GRID_TILE_H) / 2,
        false, false
    );
}

void renderPlayEditor(
    SDL_Renderer *renderer,
    const Resources &/*resources*/,
    State &state) {
    renderGrid(renderer, state, 0, 0, true, true);

    state.stateTransient.renderCounter.record();

    // ui borders
    {
        SDL_Rect rectUiBottom = getRectPlayUiBottom();
        SDL_Rect rectUiRight = getRectPlayUiRight();
        SDL_Rect rectUiMagnifier = getRectPlayUiMagnifier();

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0xff);
        SDL_RenderFillRect(renderer, &rectUiBottom);
        SDL_RenderFillRect(renderer, &rectUiRight);

        SDL_SetRenderDrawColor(
            renderer, UI_COL.r, UI_COL.g, UI_COL.b, UI_COL.a
        );
        SDL_RenderDrawLine(
            renderer,
            rectUiBottom.x, rectUiBottom.y,
            rectUiBottom.x + rectUiBottom.w, rectUiBottom.y
        );
        SDL_RenderDrawLine(
            renderer,
            rectUiRight.x, rectUiRight.y,
            rectUiRight.x, rectUiRight.y + rectUiRight.h
        );
        SDL_RenderDrawRect(renderer, &rectUiMagnifier);
    }
}

void render(
    SDL_Renderer *renderer,
    const Resources &resources,
    State &state) {
    switch (state.room) {
    case Room::MAIN_MENU:
        renderMainMenu(renderer, resources, state);
        return;
    case Room::PLAY:
    case Room::EDITOR:
        renderPlayEditor(renderer, resources, state);
        return;
    case Room::LEVELS:
        return;
    default:
        assert(false);
    }
}
