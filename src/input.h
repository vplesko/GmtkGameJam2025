struct Input {
    bool quit = false;

    bool pauseToggle = false;

    bool quickSave = false;
    bool quickLoad = false;

    bool brushSizeInc = false;
    bool brushSizeDec = false;
    bool brushElemPrev = false;
    bool brushElemNext = false;

    void reset() { *this = {}; }
};

bool isMouseLeftDown() {
    return !ImGui::GetIO().WantCaptureMouse &&
        SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK;
}

bool isMouseRightDown() {
    return !ImGui::GetIO().WantCaptureMouse &&
        SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_RMASK;
}

Vec2i getMousePos() {
    Vec2i v;
    SDL_GetMouseState(&v.x, &v.y);

    return v;
}

bool cursorInside(SDL_Rect rect) {
    SDL_Point p = {getMousePos().x, getMousePos().y};
    return SDL_PointInRect(&p, &rect);
}

Vec2i getCursorTile() {
    return screenToGrid(getMousePos());
}

SDL_Rect getRectPlayUiBottom() {
    return {0, SCREEN_H - UI_BOTTOM_H, SCREEN_W - UI_RIGHT_W, UI_BOTTOM_H};
}

SDL_Rect getRectPlayUiRight() {
    return {
        SCREEN_W - UI_RIGHT_W, 0,
        UI_RIGHT_W, SCREEN_H - getRectPlayUiBottom().h
    };
}

SDL_Rect getRectPlayUiMagnifier() {
    return {
        getRectPlayUiBottom().x + getRectPlayUiBottom().w,
        getRectPlayUiBottom().y,
        getRectPlayUiRight().w,
        getRectPlayUiBottom().h
    };
}

void handleInputMainMenu(State &state, const Input &input) {
    (void)input;
#ifndef __EMSCRIPTEN__
    if (input.quit) {
        state.stateTransient.quit = true;
    }
#endif

    // Dear ImGui does not have innate support for alignments.
    // Instead, use workarounds to center buttons in the main menu.
    ImGuiStyle& style = ImGui::GetStyle();
    float width = ImGui::CalcTextSize("EDITOR").x + style.FramePadding.x * 2;

    ImGui::SetNextWindowPos(ImVec2((SCREEN_W - width) / 2, SCREEN_H / 2));
    ImGui::Begin(
        "Main Menu",
        nullptr,
        ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoBackground);

    if (ImGui::Button("PLAY", ImVec2(width, 0))) {
        state.roomNext = Room::LEVELS;
    }
    if (ImGui::Button("EDITOR", ImVec2(width, 0))) {
        state.roomNext = Room::EDITOR;
    }

#ifndef __EMSCRIPTEN__
    if (ImGui::Button("QUIT", ImVec2(width, 0))) {
        state.stateTransient.quit = true;
    }
#endif

    ImGui::End();
}

void defineImGuiPopupLoadFrom(State &state, Room leadsTo) {
    if (ImGui::BeginPopupModal(
        "loadFrom", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputTextWithHint(
            "fileName",
            "Enter level file name",
            state.stateUi.fileNameForImGui,
            IM_ARRAYSIZE(state.stateUi.fileNameForImGui));

    // Clipboard is disabled in WASM for security reasons.
#ifndef __EMSCRIPTEN__
        ImGui::Checkbox(
            "Load from clipboard", &state.stateUi.clipboardForImGui);
#endif

        if (ImGui::Button("LOAD")) {
            if (state.stateUi.clipboardForImGui) {
                handleLoadFromClipboard(state, true);
            } else {
                handleLoadFromFile(
                    state, state.stateUi.fileNameForImGui, true);
            }
            state.roomNext = leadsTo;
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::Button("CANCEL")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void handleInputPlayEditor(State &state, const Input &input) {
    // keyboard controls

    if (input.quit) {
        if (state.room == Room::PLAY) {
            state.roomNext = Room::MAIN_MENU;
        } else if (state.room == Room::EDITOR) {
            state.statePlay.message =
                "We don't want to risk you losing unsaved progress. Use the quit button in the right hand panel to exit the editor. You may need to scroll down to see it.";
        }
    }

    if (input.pauseToggle) {
        state.stateUi.paused = !state.stateUi.paused;
    }

    if (input.brushSizeInc) {
        brushSizeInc(state);
        if (state.room == Room::PLAY) { brushSizeReduceForLimit(state); }
    }
    if (input.brushSizeDec) { brushSizeDec(state); }
    if (input.brushElemNext) {
        if (state.room == Room::PLAY) { brushElemNextAvail(state); }
        else { brushElemNext(state); }
    }
    if (input.brushElemPrev) {
        if (state.room == Room::PLAY) { brushElemPrevAvail(state); }
        else { brushElemPrev(state); }
    }

    // bottom panel

    ImGui::SetNextWindowPos(ImVec2(
        getRectPlayUiBottom().x, getRectPlayUiBottom().y));
    ImGui::SetNextWindowSize(ImVec2(
        getRectPlayUiBottom().w, getRectPlayUiBottom().h));
    ImGui::Begin(
        "Bottom",
        nullptr,
        ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoBackground);

    ImGui::Checkbox("Pause", &state.stateUi.paused);

    ImGui::SameLine();
    ImGui::Text("FPS: %zu", state.stateTransient.renderCounter.value());

    {
        ImGui::SameLine();
        ImGui::Text("Pxls:");

        float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
        ImGui::SameLine(0.0f, spacing);
        ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
        if (ImGui::ArrowButton("##brushSizeDec", ImGuiDir_Left)) {
            brushSizeDec(state);
        }
        ImGui::SameLine(0.0f, spacing);
        if (ImGui::ArrowButton("##right", ImGuiDir_Right)) {
            brushSizeInc(state);
            if (state.room == Room::PLAY) { brushSizeReduceForLimit(state); }
        }
        ImGui::PopItemFlag();

        state.stateUi.brushSize = std::clamp(
            state.stateUi.brushSize, 1, BRUSH_MAX);

        ImGui::SameLine(0.0f, spacing);
        ImGui::Text("%d", state.stateUi.brushSize);
    }

    {
        Vec2i pos = getCursorTile();
        pos.x = std::clamp(pos.x, 0, GRID_W - 1) + 1;
        pos.y = std::clamp(pos.y, 0, GRID_H - 1) + 1;

        ImGui::SameLine();
        ImGui::Text("Pos: %d,%d", pos.x, pos.y);
    }

    {
        ImGui::SameLine();
        std::stringstream ss;
        Vec2i cursorTile = getCursorTile();
        if (state.statePlay.tiles.validPos(cursorTile)) {
            Element elem = elemAt(state.statePlay.tiles, cursorTile);
            if (elem != Element::EMPTY) {
                ss << "Elem: " << getElemName(elem);
            }
        }
        ImGui::Text("%s", ss.str().data());
    }

    ImGui::TextWrapped("%s", state.statePlay.message.c_str());

    ImGui::End();

    // right side panel

    ImGui::SetNextWindowPos(ImVec2(
        getRectPlayUiRight().x, getRectPlayUiRight().y));
    ImGui::SetNextWindowSize(ImVec2(
        getRectPlayUiRight().w, getRectPlayUiRight().h));
    ImGui::Begin(
        "Right",
        nullptr,
        ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoBackground);

    ImGui::SeparatorText("Actions");
    for (int i = 0; i < (int)Element::OOB; ++i) {
        Element elem = (Element)i;

        if (state.room == Room::PLAY) {
            if (state.stateLevel.elemBrushLimit[i] != 0) {
                std::stringstream ss;
                ss << std::setw(10) << getElemName(elem) << " x ";
                if (state.statePlay.elemBrushLimit[i] < 0) {
                    ss << "INF";
                } else {
                    ss << std::setw(3) << state.statePlay.elemBrushLimit[i];
                }

                int elemSel = (int)state.stateUi.brushElem;
                ImGui::RadioButton(ss.str().data(), &elemSel, i);
                state.stateUi.brushElem = (Element)elemSel;
            }
        } else if (state.room == Room::EDITOR) {
            int elemSel = (int)state.stateUi.brushElem;
            ImGui::RadioButton(getElemName(elem), &elemSel, i);
            state.stateUi.brushElem = (Element)elemSel;

            ImGui::SameLine();
            ImGui::PushID(i);
            ImGui::SetNextItemWidth(getRectPlayUiRight().w / 2);
            ImGui::InputInt("##brushLimit", &state.statePlay.elemBrushLimit[i]);
            clampInPlace(state.statePlay.elemBrushLimit[i], -1, 999);
            ImGui::PopID();
        }
    }

    ImGui::SeparatorText("Goals");
    if (state.room == Room::PLAY) {
        for (Goal goal: state.statePlay.goals) {
            std::stringstream ss;
            ss << getElemName(goal.elem);
            if (goal.kind == Goal::ADD) { ss << "++"; }
            else if (goal.kind == Goal::SUB) { ss << "--"; }
            ss << ": ";
            if (state.room == Room::PLAY) {
                ss << goalProgress(state, goal) << '/';
            }
            ss << goal.req;

            ImGui::Text("%s", ss.str().data());
        }
    } else if (state.room == Room::EDITOR) {
        std::optional<size_t> deleteGoal;
        for (size_t i = 0; i < state.statePlay.goals.size(); ++i) {
            Goal &goal = state.statePlay.goals[i];

            ImGui::PushID(i);

            ImGui::Text("Goal %zu", i + 1);

            ImGui::SameLine();
            if (ImGui::Button("X")) {
                deleteGoal = i;
            }

            ImGui::Indent();

            int elemSel = (int)goal.elem;
            ImGui::Combo("##goalElem",
                &elemSel, ELEM_NAMES.data(), ELEM_NAMES.size());
            goal.elem = (Element)elemSel;

            int kindSel = (int)goal.kind;
            ImGui::Combo("##goalKind",
                &kindSel, Goal::KIND_LABELS.data(), Goal::Kind::_SIZE);
            goal.kind = (Goal::Kind)kindSel;

            ImGui::InputInt("##goalReq", &goal.req);
            clampInPlace(goal.req, 0, 999);

            ImGui::Unindent();

            ImGui::PopID();
        }

        if (deleteGoal.has_value()) {
            state.statePlay.goals.erase(
                state.statePlay.goals.begin() + *deleteGoal);
        }

        if (ImGui::Button("+")) {
            state.statePlay.goals.push_back({});
        }
    }

    ImGui::SeparatorText("");
    bool reset = false, next = false, quit = false;
    if (state.room == Room::PLAY) {
        reset = ImGui::Button("RESTART");

        ImGui::SameLine();
        quit = ImGui::Button("QUIT");

        if (allGoalsMet(state)) { next = ImGui::Button("WIN!"); }
        else { ImGui::Text("Not done yet."); }
    } else if (state.room == Room::EDITOR) {
        if (ImGui::Button("SAVE")) {
            ImGui::OpenPopup("saveAs");
        }

        if (ImGui::BeginPopupModal(
            "saveAs", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::InputTextWithHint(
                "File name",
                "Enter level file name",
                state.stateUi.fileNameForImGui,
                IM_ARRAYSIZE(state.stateUi.fileNameForImGui));

#ifndef __EMSCRIPTEN__
            ImGui::Checkbox(
                "Save to clipboard", &state.stateUi.clipboardForImGui);
#endif

            if (ImGui::Button("SAVE")) {
                state.stateLevel = state.statePlay;
                if (state.stateUi.clipboardForImGui) {
                    saveToClipboard(state.stateLevel);
                } else {
                    saveToFile(
                        state.stateLevel, state.stateUi.fileNameForImGui);
                }
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::Button("CANCEL")) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::SameLine();
        if (ImGui::Button("LOAD")) {
            ImGui::OpenPopup("loadFrom");
        }
        defineImGuiPopupLoadFrom(state, state.room);

        ImGui::SeparatorText("");
        {
            if (ImGui::Button("CLEAR")) { state.clear(); }

            ImGui::SameLine();
            if (ImGui::Button("RESET")) { state.resetPlay(); }
        }

        ImGui::SeparatorText("");
        quit = ImGui::Button("QUIT");
    }

    // brush conversions

    if (state.room == Room::PLAY) {
        brushSizeReduceForLimit(state);
    }

    if (isMouseLeftDown()) {
        SDL_Rect rect = getBrushRect(state.stateUi.brushSize);
        if (state.room == Room::EDITOR ||
            brushFullAvailable(
                state, state.stateUi.brushElem, rect.w * rect.h)) {
            for (int x = rect.x; x < rect.x + rect.w; ++x) {
                for (int y = rect.y; y < rect.y + rect.h; ++y) {
                    if (state.statePlay.tiles.validPos(x, y) &&
                        (
                            state.room == Room::EDITOR ||
                            mayBrushPlaceOnto(
                                state.stateUi.brushElem,
                                elemAt(state.statePlay.tiles, x, y)
                            )
                        )) {
                        state.statePlay.tiles.at(x, y) =
                            Tile::createTile(state.stateUi.brushElem);
                        if (state.room == Room::PLAY) {
                            --state.statePlay.elemBrushLimit[
                                (int)state.stateUi.brushElem
                            ];
                        }
                    }
                }
            }
        }
    }

    if (isMouseRightDown()) {
        SDL_Rect rect = getBrushRect(state.stateUi.brushSize);
        if (state.room == Room::EDITOR) {
            for (int x = rect.x; x < rect.x + rect.w; ++x) {
                for (int y = rect.y; y < rect.y + rect.h; ++y) {
                    if (state.statePlay.tiles.validPos(x, y)) {
                        state.statePlay.tiles.at(x, y) =
                            Tile::createTile(Element::EMPTY);
                    }
                }
            }
        }
    }

    // save and load

    if (input.quickLoad) {
        handleLoadFromClipboard(state, false);
    } else if (input.quickSave) {
        saveToClipboard(state.statePlay);
    }

    // transitions

    if (reset) {
        state.resetPlay();
    } else if (next) {
        state.roomNext = Room::LEVELS;
    } else if (quit) {
        state.roomNext = Room::MAIN_MENU;
    }

    ImGui::End();
}

void handleInputLevels(State &state, const Input &input) {
    if (input.quit) {
        state.roomNext = Room::MAIN_MENU;
    }

    // Dear ImGui does not have innate support for alignments.
    // Instead, use workarounds to center buttons in the main menu.
    float width = SCREEN_W / 2;

    ImGui::SetNextWindowPos(ImVec2((SCREEN_W - width) / 2, 0));
    ImGui::Begin(
        "Levels",
        nullptr,
        ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoBackground);

    for (const auto &entry: LEVEL_ENTRIES) {
        if (ImGui::Button(entry.title, ImVec2(width, 0))) {
            handleLoadFromFile(state, entry.file, false);

            state.stateLevel.title = entry.title;
            state.stateLevel.message = entry.message;

            if (strlen(entry.file) + 1 <=
                ARR_LEN(state.stateUi.fileNameForImGui)) {
                memcpy(
                    state.stateUi.fileNameForImGui,
                    entry.file,
                    strlen(entry.file) + 1);
            }

            state.roomNext = Room::PLAY;
        }
    }

    if (ImGui::Button("Load custom level", ImVec2(width, 0))) {
        ImGui::OpenPopup("loadFrom");
    }
    defineImGuiPopupLoadFrom(state, Room::PLAY);

    if (ImGui::Button("QUIT", ImVec2(width, 0))) {
        state.roomNext = Room::MAIN_MENU;
    }

    ImGui::End();
}

void handleInput(State &state, const Input &input) {
    switch (state.room) {
    case Room::MAIN_MENU:
        handleInputMainMenu(state, input);
        return;
    case Room::PLAY:
    case Room::EDITOR:
        handleInputPlayEditor(state, input);
        return;
    case Room::LEVELS:
        handleInputLevels(state, input);
        return;
    default:
        assert(false);
    }
}
