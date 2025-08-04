enum class Element : char {
    EMPTY,
    WATER,
    STEAM,
    STONE,
    STONE_WALL,
    DIRT,
    DIRT_WALL,
    MUD,
    MUD_WALL,
    SAND,
    SEED,
    PLANT,
    FLOWER,
    RABBIT,
    WOLF,
    FLESH,
    HEATER,
    COOLER,
    OOB // must be the last and also denotes the number of different elements
};

// must be an array of const char* for API compatibility with Dear ImGui
constexpr std::array ELEM_NAMES = {
    "Empty",
    "Water",
    "Steam",
    "Stone",
    "Stone wall",
    "Dirt",
    "Dirt wall",
    "Mud",
    "Mud wall",
    "Sand",
    "Seed",
    "Plant",
    "Flower",
    "Rabbit",
    "Wolf",
    "Flesh",
    "Heater",
    "Cooler",
};
// reminder for when adding new elements
static_assert(ELEM_NAMES.size() == (size_t)Element::OOB);

const char* getElemName(Element elem) {
    size_t ind = (int)elem;
    assert(validIndex(ind, ELEM_NAMES.size()));

    return ELEM_NAMES[ind];
}

Color unpackToColor(int hex) {
    Color c;
    c.r = (hex & 0xff0000) >> 16;
    c.g = (hex & 0xff00) >> 8;
    c.b = hex & 0xff;
    return c;
}

Color getElemColor(Element elem, int noise) {
    switch (elem) {
    case Element::EMPTY:
        return {0, 0, 0};
    case Element::WATER:
        return unpackToColor(0x00396d);
    case Element::STEAM:
        return unpackToColor(0xc7cfdd);
    case Element::STONE:
    case Element::STONE_WALL: {
        std::array<int, 4> cols = {
            0x3c3c3c, 0x787878, 0xaaaaaa, 0x333941};
        return unpackToColor(cols[noise % cols.size()]);
    }
    case Element::DIRT:
    case Element::DIRT_WALL: {
        std::array<int, 2> cols = {0x6e4c30, 0xa26d3f};
        return unpackToColor(cols[noise % cols.size()]);
    }
    case Element::MUD:
    case Element::MUD_WALL:
        return unpackToColor(0x391f21);
    case Element::SAND: {
        std::array<int, 4> cols = {0xfcce2d, 0xfcce2d, 0xfcce2d, 0xf3bd2d};
        return unpackToColor(cols[noise % cols.size()]);
    }
    case Element::SEED:
        return unpackToColor(0xa9b835);
    case Element::PLANT:
        return {0x5a, 0x94, 0x4a};
    case Element::FLOWER: {
        std::array<int, 4> cols = {0xcb007a, 0xfaff04, 0xf58e32, 0x984bca};
        return unpackToColor(cols[noise % cols.size()]);
    }
    case Element::RABBIT:
        return unpackToColor(0xf6ca9f);
    case Element::WOLF:
        return unpackToColor(0x92a1b9);
    case Element::FLESH:
        return unpackToColor(0xed1c24);
    case Element::HEATER:
        return unpackToColor(0xff0000);
    case Element::COOLER:
        return unpackToColor(0x60f7f2);
    case Element::OOB:
        assert(false);
    }
    return {};
}

Element getElemWallAlt(Element elem) {
    if (elem == Element::STONE) { return Element::STONE_WALL; }
    if (elem == Element::STONE_WALL) { return Element::STONE; }
    if (elem == Element::DIRT) { return Element::DIRT_WALL; }
    if (elem == Element::DIRT_WALL) { return Element::DIRT; }
    if (elem == Element::MUD) { return Element::MUD_WALL; }
    if (elem == Element::MUD_WALL) { return Element::MUD; }
    return elem;
}

bool mayBrushPlaceOnto(Element src, Element dst) {
    if (src == dst) return false;

    return src == Element::EMPTY || dst == Element::EMPTY ||
        (dst == Element::STEAM);
}

bool maySwapOnto(Element src, Element dst) {
    return dst == Element::EMPTY ||
        (src == Element::WATER && dst == Element::STEAM) ||
        // this makes a difference because dirt interacts with water only in
        // cardinal directions, while water can also fall diagonally
        (src == Element::WATER && dst == Element::DIRT) ||
        (src == Element::STONE && dst == Element::WATER) ||
        (src == Element::STONE && dst == Element::STEAM) ||
        (src == Element::DIRT && dst == Element::WATER) ||
        (src == Element::DIRT && dst == Element::STEAM) ||
        (src == Element::MUD && dst == Element::WATER) ||
        (src == Element::MUD && dst == Element::STEAM) ||
        (src == Element::SAND && dst == Element::WATER) ||
        (src == Element::SAND && dst == Element::STEAM) ||
        (src == Element::SEED && dst == Element::STEAM) ||
        (src == Element::PLANT && dst == Element::STEAM) ||
        (src == Element::FLOWER && dst == Element::STEAM) ||
        (src == Element::RABBIT && dst == Element::WATER) ||
        (src == Element::RABBIT && dst == Element::STEAM) ||
        (src == Element::WOLF && dst == Element::WATER) ||
        (src == Element::WOLF && dst == Element::STEAM) ||
        (src == Element::FLESH && dst == Element::WATER) ||
        (src == Element::FLESH && dst == Element::STEAM) ||
        (src == Element::HEATER && dst == Element::WATER) ||
        (src == Element::HEATER && dst == Element::STEAM) ||
        (src == Element::COOLER && dst == Element::WATER) ||
        (src == Element::COOLER && dst == Element::STEAM);
}
