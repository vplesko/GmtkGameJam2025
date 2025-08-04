constexpr int VERSION = 3;

constexpr int SCREEN_W = 640, SCREEN_H = 480;
constexpr float MAX_DELTA_TIME = 0.01;

constexpr int UPDATES_PER_SEC = 60;
constexpr float UPDATE_PERIOD = 1.0 / UPDATES_PER_SEC;

constexpr char RES_MUSIC[] = "res/music/Path_to_Lake_Land.ogg";

constexpr int UI_BOTTOM_H = 80;
constexpr int UI_RIGHT_W = 160;
constexpr int UI_MAGN = 4;
constexpr Color UI_COL = {0xff, 0xff, 0xff};
constexpr Color UI_COL_NONE = {0x7f, 0x7f, 0x7f};
constexpr Color UI_COL_GOAL_MET = {0, 0xff, 0};

constexpr int GRID_TILE_W = 2, GRID_TILE_H = GRID_TILE_W;
constexpr int GRID_W = (SCREEN_W - UI_RIGHT_W) / GRID_TILE_W;
constexpr int GRID_H = (SCREEN_H - UI_BOTTOM_H) / GRID_TILE_H;

constexpr int COL_NOISE_MAX = 4;
constexpr int BRUSH_MAX = 128;

struct LevelEntry {
    const char *file;
    const char *title;
    const char *message;
};
constexpr char LEVEL_MAIN_MENU[] = "res/lvls/menu.lvl";
constexpr std::array LEVEL_ENTRIES = {
    LevelEntry {
        .file = "res/lvls/lvl1.lvl",
        .title = "1 - Heat",
        .message = "Your cursor is holding a single artificial heater. Dump it above the water to create steam. Click the WIN! button when it shows up.",
    },
    LevelEntry {
        .file = "res/lvls/lvl2.lvl",
        .title = "2 - Cycle of Water",
        .message = "You are now holding a cooler. Place it on the wall block in the sky. It will cool the clouds and cause rain to fall - thus closing the artificial cycle of water. Press RESTART if you get stuck.",
    },
    LevelEntry {
        .file = "res/lvls/lvl3.lvl",
        .title = "3 - Underground Stream",
        .message = "You are now able to clear out tiles from the level. Use that to get water to the heater on the bottom and establish the water cycle. Mouse wheel up to increase the size of your brush.",
    },
    LevelEntry {
        .file = "res/lvls/lvl4.lvl",
        .title = "4 - Where the Wild Roses Grow",
        .message = "There are some seeds in the ground on that hill there. See if you can make them sprout into flowers. You have limited resources, use the RESTART button if you get stuck.",
    },
    LevelEntry {
        .file = "res/lvls/lvl5.lvl",
        .title = "5 - Circle of Life",
        .message = "Rabbits may be cute, but they'd eat all the plants if left to their own devices. Wolves eat rabbits and the remains provide nutrients for the plants. See if you can balance these out.",
    },
};
