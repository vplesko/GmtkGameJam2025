enum class Room {
    MAIN_MENU,
    PLAY,
    EDITOR,
    LEVELS,
    _SIZE
};

struct Tile {
    Element elem = {};
    // char to reduce memory usage
    char colNoise = 0;

    static Tile createTile(Element elem) {
        return Tile {
            .elem = elem,
            .colNoise = (char)getRand(COL_NOISE_MAX),
        };
    }
};

struct Tiles {
    int w() const { return (int)grid.size(); }
    int h() const { return (int)grid.front().size(); }

    bool validPos(int x, int y) const {
        return validIndex(x, w()) && validIndex(y, h());
    }
    bool validPos(Vec2i v) const { return validPos(v.x, v.y); }

    Tile& at(int x, int y) {
        assert(validPos(x, y));

        return grid[x][y];
    }

    const Tile& at(int x, int y) const {
        assert(validPos(x, y));

        return grid[x][y];
    }

private:
    std::array<std::array<Tile, GRID_H>, GRID_W> grid = {};
};

struct Goal {
    enum Kind {
        CNT,
        ADD,
        SUB,
        _SIZE
    };

    // must be an array of const char* for API compatibility with Dear ImGui
    static constexpr std::array KIND_LABELS = {
        "AMOUNT",
        "RATE OF ADDED",
        "RATE OF REMOVED",
    };
    static_assert(KIND_LABELS.size() == (size_t)Goal::Kind::_SIZE);

    Element elem = {};
    Kind kind = {};
    int req = 0;
};

struct StatePlay {
    Tiles tiles = Tiles();

    // negative for no limit
    std::array<int, (int)Element::OOB> elemBrushLimit = {};

    std::vector<Goal> goals;
    std::string title, message;
};

struct StateUi {
    bool paused = false;

    Element brushElem = Element::EMPTY;
    int brushSize = 1;

    char fileNameForImGui[256] = {};
    bool clipboardForImGui = false;
};

struct StateTransient {
    bool quit = false;
    RegularTimer updateTimer = RegularTimer(UPDATE_PERIOD);
    EventCounter renderCounter = EventCounter(1000);

    VectorBool2d updated = VectorBool2d(GRID_W, GRID_H);
    std::array<int, (int)Element::OOB> elemCnts = {};
    std::array<EventCounterDiscrete, (int)Element::OOB> elemAdds = {};
    std::array<EventCounterDiscrete, (int)Element::OOB> elemSubs = {};

    StateTransient() {
        for (auto &it: elemAdds) {
            it = EventCounterDiscrete(2 * UPDATES_PER_SEC);
        }
        for (auto &it: elemSubs) {
            it = EventCounterDiscrete(2 * UPDATES_PER_SEC);
        }
    }
};

struct State {
    // at start, set room to an invalid value to force transition to main menu
    Room room = Room::_SIZE, roomNext = Room::MAIN_MENU;

    StatePlay statePlay, stateLevel;
    StateUi stateUi;
    StateTransient stateTransient;

    void clear() {
        statePlay = StatePlay();
        stateTransient = StateTransient();
    }

    void reset() {
        statePlay = StatePlay();
        stateLevel = StatePlay();
        stateTransient = StateTransient();
    }

    void resetPlay() {
        statePlay = stateLevel;
        stateTransient = StateTransient();
    }

    bool shouldQuit() const {
        return stateTransient.quit;
    }
};

int goalProgress(const State &state, Goal goal) {
    switch (goal.kind) {
    case Goal::CNT:
        return state.stateTransient.elemCnts[(int)goal.elem];
    case Goal::ADD:
        return state.stateTransient.elemAdds[(int)goal.elem].value();
    case Goal::SUB:
        return state.stateTransient.elemSubs[(int)goal.elem].value();
    default:
        assert(false);
        return 0;
    }
}

bool goalMet(const State &state, Goal goal) {
    return goalProgress(state, goal) >= goal.req;
}

bool allGoalsMet(const State &state) {
    for (Goal goal: state.statePlay.goals) {
        if (!goalMet(state, goal)) { return false; }
    }
    return true;
}

Tile oobTile() {
    return Tile{ .elem = Element::OOB };
}

Tile tileAtOrOob(const Tiles &tiles, int x, int y) {
    if (!tiles.validPos(x, y)) {
        return oobTile();
    }
    return tiles.at(x, y);
}

Element elemAt(const Tiles &tiles, int x, int y) {
    return tileAtOrOob(tiles, x, y).elem;
}

Element elemAt(const Tiles &tiles, Vec2i v) {
    return elemAt(tiles, v.x, v.y);
}

Element elemAtOffset(const Tiles &tiles, int x, int y, int dx, int dy) {
    return elemAt(tiles, x + dx, y + dy);
}

Element elemAtOffset(const Tiles &tiles, int x, int y, Vec2i off) {
    return elemAt(tiles, x + off.x, y + off.y);
}

bool tileIsEmpty(const Tiles &tiles, int x, int y) {
    return elemAt(tiles, x, y) == Element::EMPTY;
}
