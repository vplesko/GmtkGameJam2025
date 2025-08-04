// -1 or +1
int randSign() {
    return getRand(2) == 0 ? -1 : +1;
}

int randSignOrZero() {
    return getRand(3) - 1;
}

bool maySwapOnto(const State &state, int srcX, int srcY, int dstX, int dstY) {
    const Tiles &tiles = state.statePlay.tiles;

    Element srcElem = elemAt(tiles, srcX, srcY);
    Element dstElem = elemAt(tiles, dstX, dstY);
    return maySwapOnto(srcElem, dstElem);
}

bool swapOntoIfMay(State &state, int srcX, int srcY, int dstX, int dstY) {
    Tiles &tiles = state.statePlay.tiles;

    if (maySwapOnto(state, srcX, srcY, dstX, dstY)) {
        std::swap(tiles.at(srcX, srcY), tiles.at(dstX, dstY));
        state.stateTransient.updated.set(dstX, dstY, true);
        return true;
    }
    return false;
}

bool disperse(State &state, int maxDispersal, int srcX, int srcY, int dx) {
    bool ret = false;

    const int dispersal = getRand(maxDispersal) + 1;

    int x = srcX;
    for (int i = 0; i < dispersal; ++i) {
        if (swapOntoIfMay(state, x, srcY, x + dx, srcY)) {
            x += dx;
            ret = true;
        } else {
            break;
        }
    }

    state.stateTransient.updated.set(x, srcY, true);

    return ret;
}

void convert(State &state, int x, int y, Element elem) {
    Tiles &tiles = state.statePlay.tiles;

    state.stateTransient.elemSubs[(int)elemAt(tiles, x, y)].record();
    tiles.at(x, y) = Tile::createTile(elem);
    state.stateTransient.elemAdds[(int)elemAt(tiles, x, y)].record();
}

std::optional<Vec2i> neighboursElem(
    const Tiles &tiles, int x, int y, Element elem) {
    for (Vec2i off: ADJ_OFF_ALL) {
        if (elemAtOffset(tiles, x, y, off.x, off.y) == elem) {
            return off;
        }
    }

    return std::nullopt;
}

std::optional<Vec2i> neighboursElemCard(
    const Tiles &tiles, int x, int y, Element elem) {
    for (Vec2i off: ADJ_OFF_CARD) {
        if (elemAtOffset(tiles, x, y, off.x, off.y) == elem) {
            return off;
        }
    }

    return std::nullopt;
}

int cntNeighboursElem(const Tiles &tiles, int x, int y, Element elem) {
    int cnt = 0;

    for (Vec2i off: ADJ_OFF_ALL) {
        if (elemAtOffset(tiles, x, y, off.x, off.y) == elem) { ++cnt; }
    }

    return cnt;
}

void updateGrid(State &state) {
    Tiles &tiles = state.statePlay.tiles;

    // reset per-update state

    for (int x = 0; x < tiles.w(); ++x) {
        for (int y = 0; y < tiles.h(); ++y) {
            state.stateTransient.updated.set(x, y, false);
        }
    }

    // conversions

    // conversions should happen in cardinal directions only,
    // movement in either cardinal or diagonal.
    // this allows more conversions to eventually happen.

    for (int x = 0; x < tiles.w(); ++x) {
        for (int y = 0; y < tiles.h(); ++y) {
            if (elemAt(tiles, x, y) == Element::WATER) {
                if (neighboursElemCard(tiles, x, y, Element::HEATER)) {
                    if (getRandChance(1, 16)) {
                        convert(state, x, y, Element::STEAM);
                    }
                }
            } else if (elemAt(tiles, x, y) == Element::STEAM) {
                if (neighboursElemCard(tiles, x, y, Element::COOLER)) {
                    if (getRandChance(1, 8)) {
                        convert(state, x, y, Element::WATER);
                    }
                }
            } else if (elemAt(tiles, x, y) == Element::DIRT) {
                auto off = neighboursElemCard(tiles, x, y, Element::WATER);
                if (off) {
                    convert(state, x, y, Element::MUD);
                    convert(state, x + off->x, y + off->y, Element::EMPTY);
                }
            } else if (elemAt(tiles, x, y) == Element::DIRT_WALL) {
                auto off = neighboursElemCard(tiles, x, y, Element::WATER);
                if (off) {
                    convert(state, x, y, Element::MUD_WALL);
                    convert(state, x + off->x, y + off->y, Element::EMPTY);
                }
            } else if (elemAt(tiles, x, y) == Element::SEED) {
                auto off = neighboursElemCard(tiles, x, y, Element::WATER);
                if (off) {
                    convert(state, x, y, Element::PLANT);
                    convert(state, x + off->x, y + off->y, Element::EMPTY);
                }

                off = neighboursElemCard(tiles, x, y, Element::MUD);
                if (off) {
                    convert(state, x, y, Element::PLANT);
                    convert(state, x + off->x, y + off->y, Element::DIRT);
                }

                off = neighboursElemCard(tiles, x, y, Element::MUD_WALL);
                if (off) {
                    convert(state, x, y, Element::PLANT);
                    convert(state, x + off->x, y + off->y, Element::DIRT_WALL);
                }

                off = neighboursElemCard(tiles, x, y, Element::FLESH);
                if (off) {
                    convert(state, x, y, Element::PLANT);
                    convert(state, x + off->x, y + off->y, Element::EMPTY);
                }
            } else if (elemAt(tiles, x, y) == Element::PLANT) {
                if (elemAtOffset(tiles, x, y, 0, -1) == Element::WATER ||
                    elemAtOffset(tiles, x, y, 0, -1) == Element::MUD ||
                    elemAtOffset(tiles, x, y, 0, -1) == Element::MUD_WALL ||
                    elemAtOffset(tiles, x, y, 0, -1) == Element::FLESH) {
                    if (getRandChance(1, 4)) {
                        if (getRandChance(1, 4)) {
                            convert(state, x, y - 1, Element::FLOWER);
                        } else {
                            convert(state, x, y - 1, Element::PLANT);
                        }
                    }
                } else if (elemAtOffset(tiles, x, y, -1, 0) == Element::WATER ||
                    elemAtOffset(tiles, x, y, -1, 0) == Element::MUD ||
                    elemAtOffset(tiles, x, y, -1, 0) == Element::MUD_WALL ||
                    elemAtOffset(tiles, x, y, -1, 0) == Element::FLESH) {
                    if (getRandChance(1, 4)) {
                        convert(state, x - 1, y, Element::PLANT);
                    }
                } else if (elemAtOffset(tiles, x, y, +1, 0) == Element::WATER ||
                    elemAtOffset(tiles, x, y, +1, 0) == Element::MUD ||
                    elemAtOffset(tiles, x, y, +1, 0) == Element::MUD_WALL ||
                    elemAtOffset(tiles, x, y, +1, 0) == Element::FLESH) {
                    if (getRandChance(1, 4)) {
                        convert(state, x + 1, y, Element::PLANT);
                    }
                }
            } else if (elemAt(tiles, x, y) == Element::WOLF) {
                auto off = neighboursElemCard(tiles, x, y, Element::RABBIT);
                if (off) {
                    if (getRandChance(1, 256)) {
                        convert(state, x + off->x, y + off->y, Element::FLESH);
                    }
                }
            } else if (elemAt(tiles, x, y) == Element::RABBIT) {
                int chanceToEatDenom = 128;
                if (auto off = neighboursElemCard(tiles, x, y, Element::FLOWER);
                    off) {
                    if (getRandChance(1, chanceToEatDenom)) {
                        convert(state, x + off->x, y + off->y, Element::EMPTY);
                    }
                } if (auto off = neighboursElemCard(
                        tiles, x, y, Element::PLANT);
                    off) {
                    if (getRandChance(1, chanceToEatDenom)) {
                        convert(state, x + off->x, y + off->y, Element::EMPTY);
                    }
                } else if (
                    int chanceToProcreate = 128;
                    cntNeighboursElem(tiles, x, y, Element::RABBIT) == 1) {
                    if (elemAt(tiles, x - 1, y) == Element::RABBIT &&
                        elemAt(tiles, x + 1, y) == Element::EMPTY) {
                        if (getRandChance(1, chanceToProcreate)) {
                            convert(state, x + 1, y, Element::RABBIT);
                        }
                    } else if (elemAt(tiles, x + 1, y) == Element::RABBIT &&
                        elemAt(tiles, x - 1, y) == Element::EMPTY) {
                        if (getRandChance(1, chanceToProcreate)) {
                            convert(state, x - 1, y, Element::RABBIT);
                        }
                    }
                }
            }
        }
    }

    // movement

    for (int y = tiles.h() - 1; y >= 0; --y) {
        for (int x = 0; x < tiles.w(); ++x) {
            if (state.stateTransient.updated.get(x, y)) { continue; }

            if (elemAt(tiles, x, y) == Element::WATER) {
                if (maySwapOnto(state, x, y, x - 1, y + 1) ||
                    maySwapOnto(state, x, y, x + 0, y + 1) ||
                    maySwapOnto(state, x, y, x + 1, y + 1)) {
                    swapOntoIfMay(state, x, y, x + randSignOrZero(), y + 1);
                } else {
                    disperse(state, 5, x, y, randSign());
                }
            } else if (elemAt(tiles, x, y) == Element::STEAM) {
                swapOntoIfMay(state, x, y, x + getRand(3) - 1, y - 1) ||
                    disperse(state, 7, x, y, randSign());
            } else if (elemAt(tiles, x, y) == Element::STONE) {
                swapOntoIfMay(state, x, y, x, y + 1);
            } else if (elemAt(tiles, x, y) == Element::DIRT) {
                swapOntoIfMay(state, x, y, x, y + 1);
            } else if (elemAt(tiles, x, y) == Element::MUD) {
                swapOntoIfMay(state, x, y, x, y + 1);
            } else if (elemAt(tiles, x, y) == Element::SAND) {
                swapOntoIfMay(state, x, y, x, y + 1) ||
                    swapOntoIfMay(state, x, y, x - 1, y + 1) ||
                    swapOntoIfMay(state, x, y, x + 1, y + 1);
            } else if (elemAt(tiles, x, y) == Element::SEED) {
                if (maySwapOnto(state, x, y, x - 1, y + 1) ||
                    maySwapOnto(state, x, y, x + 0, y + 1) ||
                    maySwapOnto(state, x, y, x + 1, y + 1)) {
                    swapOntoIfMay(state, x, y, x + randSignOrZero(), y + 1);
                }
            } else if (elemAt(tiles, x, y) == Element::PLANT) {
                swapOntoIfMay(state, x, y, x, y + 1);
            } else if (elemAt(tiles, x, y) == Element::FLOWER) {
                if (maySwapOnto(state, x, y, x + 0, y + 1)) {
                    swapOntoIfMay(state, x, y, x + randSignOrZero(), y + 1);
                }
            } else if (elemAt(tiles, x, y) == Element::RABBIT) {
                int sgn = randSign();
                if (!swapOntoIfMay(state, x, y, x, y + 1)) {
                    if (!maySwapOnto(state, x, y, x + sgn, y + 2)) {
                        swapOntoIfMay(state, x, y, x + sgn, y + 1) ||
                            swapOntoIfMay(state, x, y, x + sgn, y) ||
                            swapOntoIfMay(state, x, y, x + sgn, y - 1);
                    }
                }
            } else if (elemAt(tiles, x, y) == Element::WOLF) {
                int sgn = randSign();
                if (!swapOntoIfMay(state, x, y, x, y + 1)) {
                    if (!maySwapOnto(state, x, y, x + sgn, y + 2)) {
                        swapOntoIfMay(state, x, y, x + sgn, y + 1) ||
                            swapOntoIfMay(state, x, y, x + sgn, y) ||
                            swapOntoIfMay(state, x, y, x + sgn, y - 1);
                    }
                }
            } else if (elemAt(tiles, x, y) == Element::HEATER) {
                swapOntoIfMay(state, x, y, x, y + 1);
            } else if (elemAt(tiles, x, y) == Element::COOLER) {
                swapOntoIfMay(state, x, y, x, y + 1);
            } else if (elemAt(tiles, x, y) == Element::FLESH) {
                swapOntoIfMay(state, x, y, x, y + 1);
            }
        }
    }
}

void updateMainMenu(
    State &state,
    const Resources &/*resources*/,
    const Input &/*input*/,
    float deltaTime) {
    // update grid
    if (state.stateTransient.updateTimer.update(deltaTime)) {
        updateGrid(state);
    }
}

void updatePlayEditor(
    State &state,
    const Resources &/*resources*/,
    const Input &/*input*/,
    float deltaTime) {
    Tiles &tiles = state.statePlay.tiles;

    // reset and/or update trackers
    state.stateTransient.elemCnts = {};
    for (auto &it: state.stateTransient.elemAdds) {
        it.advance();
    }
    for (auto &it: state.stateTransient.elemSubs) {
        it.advance();
    }

    // update grid
    if (!state.stateUi.paused &&
        state.stateTransient.updateTimer.update(deltaTime)) {
        updateGrid(state);
    }

    // element counters
    for (int i = 0; i < (int)Element::OOB; ++i) {
        Element elem = (Element)i;

        for (int x = 0; x < tiles.w(); ++x) {
            for (int y = 0; y < tiles.h(); ++y) {
                if (elemAt(tiles, x, y) == elem) {
                    ++state.stateTransient.elemCnts[i];
                }
            }
        }
    }
}

void update(
    State &state,
    const Resources &resources,
    const Input &input,
    float deltaTime) {
    switch (state.room) {
    case Room::MAIN_MENU:
        updateMainMenu(state, resources, input, deltaTime);
        return;
    case Room::PLAY:
    case Room::EDITOR:
        updatePlayEditor(state, resources, input, deltaTime);
        return;
    case Room::LEVELS:
        return;
    default:
        assert(false);
    }
}

void roomOnEnterMainMenu(State &state, Resources &resources) {
    if (!Mix_PlayingMusic()) {
        Mix_PlayMusic(resources.music.get(), -1);
    }

    handleLoadFromFile(state, LEVEL_MAIN_MENU, false);
}

void roomOnEnterPlay(State &state) {
    state.stateUi.paused = false;
    if (brushElemLimit(state) == 0) { brushElemNextAvail(state); }
    brushSizeReduceForLimit(state);
}

void roomOnEnterEditor(State &state) {
    state.stateUi.paused = true;
}

void preUpdates(State &state, Resources &resources) {
    if (state.room != state.roomNext) {
        state.room = state.roomNext;
        state.resetPlay();

        if (state.room == Room::MAIN_MENU) {
            roomOnEnterMainMenu(state, resources);
        } else if (state.room == Room::PLAY) {
            roomOnEnterPlay(state);
        } else if (state.room == Room::EDITOR) {
            roomOnEnterEditor(state);
        }
    }
}

void postUpdates(State &/*state*/) {
}
