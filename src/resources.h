struct Resources {
    SdlMusicPtr music;
};

bool init(Resources &resources, SDL_Renderer */*renderer*/) {
    resources.music = createMusic(RES_MUSIC);

    return true;
}
