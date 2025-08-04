Vec2i getCursorTile();

SDL_Rect getBrushRect(int brushSize) {
    Vec2i cursorTile = getCursorTile();

    SDL_Rect rect;
    rect.x = cursorTile.x - (brushSize - 1) / 2;
    rect.y = cursorTile.y - (brushSize - 1) / 2;
    rect.w = brushSize;
    rect.h = brushSize;

    return rect;
}

int brushElemLimit(const State &state) {
    return state.statePlay.elemBrushLimit[(int)state.stateUi.brushElem];
}

bool brushNoneLeft(const State &state) {
    for (int limit: state.statePlay.elemBrushLimit) {
        if (limit != 0) { return false; }
    }
    return true;
}

bool brushFullAvailable(const State &state, Element elem, int amount = 1) {
    int avail = state.statePlay.elemBrushLimit[(int)elem];
    return avail < 0 || avail >= amount;
}

int brushSizeReduceForLimit(int currSize, int limit) {
    if (limit < 0) return currSize;

    while (currSize > 1 && currSize * currSize > limit) { --currSize; }

    return currSize;
}

void brushSizeReduceForLimit(State &state) {
    state.stateUi.brushSize = brushSizeReduceForLimit(
        state.stateUi.brushSize, brushElemLimit(state));
}

void brushSizeInc(State &state) {
    state.stateUi.brushSize = std::min(state.stateUi.brushSize + 1, BRUSH_MAX);
}

void brushSizeDec(State &state) {
    state.stateUi.brushSize = std::max(state.stateUi.brushSize - 1, 1);
}

void brushElemNext(State &state) {
    int ind = (int)state.stateUi.brushElem + 1;
    if (ind < 0 || ind >= (int)Element::OOB) {
        ind = 0;
    }
    state.stateUi.brushElem = (Element)ind;
}

void brushElemNextAvail(State &state) {
    if (state.room == Room::PLAY) {
        if (brushNoneLeft(state)) { return; }

        int ind;
        do {
            ind = (int)state.stateUi.brushElem + 1;
            if (ind < 0 || ind >= (int)Element::OOB) {
                ind = 0;
            }
            state.stateUi.brushElem = (Element)ind;
        } while (state.statePlay.elemBrushLimit[ind] == 0);

        brushSizeReduceForLimit(state);
    } else {
        brushElemNext(state);
    }
}

void brushElemPrev(State &state) {
    int ind = (int)state.stateUi.brushElem - 1;
    if (ind < 0 || ind >= (int)Element::OOB) {
        ind = (int)Element::OOB - 1;
    }
    state.stateUi.brushElem = (Element)ind;
}

void brushElemPrevAvail(State &state) {
    if (state.room == Room::PLAY) {
        if (brushNoneLeft(state)) { return; }

        int ind;
        do {
            ind = (int)state.stateUi.brushElem - 1;
            if (ind < 0 || ind >= (int)Element::OOB) {
                ind = (int)Element::OOB - 1;
            }
            state.stateUi.brushElem = (Element)ind;
        } while (state.statePlay.elemBrushLimit[ind] == 0);

        brushSizeReduceForLimit(state);
    } else {
        brushElemPrev(state);
    }
}
