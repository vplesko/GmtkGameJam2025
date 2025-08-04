constexpr std::array ELEMS_V3 = {
    Element::EMPTY,
    Element::WATER,
    Element::STEAM,
    Element::STONE,
    Element::STONE_WALL,
    Element::DIRT,
    Element::DIRT_WALL,
    Element::MUD,
    Element::MUD_WALL,
    Element::SAND,
    Element::SEED,
    Element::PLANT,
    Element::FLOWER,
    Element::RABBIT,
    Element::WOLF,
    Element::FLESH,
    Element::HEATER,
    Element::COOLER,
};

constexpr std::array ELEMS_V2 = {
    Element::EMPTY,
    Element::WATER,
    Element::STEAM,
    Element::STONE,
    Element::STONE_WALL,
    Element::DIRT,
    Element::DIRT_WALL,
    Element::MUD,
    Element::MUD_WALL,
    Element::SAND,
    Element::SEED,
    Element::PLANT,
    Element::FLOWER,
    Element::HEATER,
    Element::COOLER,
};

constexpr std::array ELEMS_V1 = {
    Element::EMPTY,
    Element::WATER,
    Element::STEAM,
    Element::STONE_WALL,
    Element::DIRT,
    Element::SAND,
    Element::HEATER,
    Element::COOLER,
};

int getElemCountVersioned(int version) {
    // reminder to update this function when adding new versions
    static_assert(VERSION == 3);

    if (version == 3) { return ELEMS_V3.size(); }
    if (version == 2) { return ELEMS_V2.size(); }
    if (version == 1) { return ELEMS_V1.size(); }

    assert(false);
    return 0;
}

template<typename T>
constexpr bool elemListMatchesLatest(const T &list) {
    if (list.size() != (size_t)Element::OOB) { return false; }

    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i] != (Element)i) { return false; }
    }

    return true;
}

bool getElemVersioned(int version, int val, Element &elem) {
    // reminder to update this function when adding new versions
    static_assert(VERSION == 3);

    if (version == 3) {
        if (!validIndex(val, ELEMS_V3.size())) {
            return false;
        }
        elem = ELEMS_V3[val];
        return true;
    } else if (version == 2) {
        if (!validIndex(val, ELEMS_V2.size())) {
            return false;
        }
        elem = ELEMS_V2[val];
        return true;
    } else if (version == 1) {
        if (!validIndex(val, ELEMS_V1.size())) {
            return false;
        }
        elem = ELEMS_V1[val];
        return true;
    }

    // reminder to keep the latest version's list up to date
    static_assert(elemListMatchesLatest(ELEMS_V3));

    return false;
}

bool readIntRange(std::istream &in, int lo, int hi, int &x) {
    in >> x;
    return !in.fail() && between(x, lo, hi);
}

std::string serialize(const StatePlay &level) {
    const Tiles &tiles = level.tiles;

    std::stringstream ss;
    ss << VERSION << std::endl;

    ss << GRID_W << std::endl;
    ss << GRID_H << std::endl;

    for (int x = 0; x < tiles.w(); ++x) {
        for (int y = 0; y < tiles.h(); ++y) {
            ss << (int)tiles.at(x, y).elem << std::endl;
        }
    }

    for (int n: level.elemBrushLimit) {
        ss << n << std::endl;
    }

    ss << level.goals.size() << std::endl;
    for (Goal goal: level.goals) {
        ss << (int)goal.elem << std::endl;
        ss << (int)goal.kind << std::endl;
        ss << goal.req << std::endl;
    }

    return ss.str();
}

bool deserialize(StatePlay &level, std::istream &in) {
    Tiles &tiles = level.tiles;

    int version = -1;
    in >> version;
    if (in.fail() || version <= 0 || version > VERSION) { return false; }

    int gridW, gridH;
    in >> gridW >> gridH;
    if (in.fail() || gridW != tiles.w() || gridH != tiles.h()) {
        return false;
    }

    for (int x = 0; x < tiles.w(); ++x) {
        for (int y = 0; y < tiles.h(); ++y) {
            Element elem;

            int elemVal;
            in >> elemVal;
            if (!getElemVersioned(version, elemVal, elem)) { return false; }

            tiles.at(x, y) = Tile::createTile(elem);
        }
    }

    for (int i = 0; i < getElemCountVersioned(version); ++i) {
        Element elem;
        if (!getElemVersioned(version, i, elem)) { return false; }

        in >> level.elemBrushLimit[(int)elem];
    }

    {
        size_t n;
        in >> n;
        for (size_t i = 0; i < n; ++i) {
            int x;
            Goal goal;

            int elemVal;
            in >> elemVal;
            if (!getElemVersioned(version, elemVal, goal.elem)) {
                return false;
            }

            if (!readIntRange(in, 0, (int)Goal::Kind::_SIZE - 1, x)) {
                return false;
            }
            goal.kind = (Goal::Kind)x;

            in >> goal.req;

            level.goals.push_back(goal);
        }
    }

    return !in.fail();
}

void saveToClipboard(const StatePlay &level) {
    if (SDL_SetClipboardText(serialize(level).data()) != 0) {
        logSdlError(SDL_GetError());
    }
}

bool saveToFile(const StatePlay &level, const char *path) {
    std::ofstream out(path);
    if (!out) { return false; }

    out << serialize(level);
    return true;
}

bool loadFromClipboard(StatePlay &level) {
    char *text = SDL_GetClipboardText();
    if (text == nullptr || strlen(text) == 0) {
        logSdlError(SDL_GetError());
        return false;
    }

    std::string str(text);
    SDL_free(text);

    std::istringstream iss(str);
    if (!deserialize(level, iss)) {
        logSdlError("Quick load failed!");
        return false;
    }

    return true;
}

bool handleLoadFromClipboard(State &state, bool pauseOnLoad) {
    std::unique_ptr<StatePlay> level = std::make_unique<StatePlay>();
    if (!loadFromClipboard(*level)) { return false; }
    state.stateLevel = *level;
    state.resetPlay();
    if (pauseOnLoad) { state.stateUi.paused = true; }
    return true;
}

bool loadFromFile(StatePlay &level, const char *path) {
    std::ifstream in(path);
    if (!in) { return false; }

    return deserialize(level, in);
}

bool handleLoadFromFile(State &state, const char *path, bool pauseOnLoad) {
    std::unique_ptr<StatePlay> level = std::make_unique<StatePlay>();
    if (!loadFromFile(*level, path)) { return false; }
    state.stateLevel = *level;
    state.resetPlay();
    if (pauseOnLoad) { state.stateUi.paused = true; }
    return true;
}
