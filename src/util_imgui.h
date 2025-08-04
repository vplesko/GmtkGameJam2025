struct ImguiSdl2RendererCleanupDefer {
    ImguiSdl2RendererCleanupDefer() {}

    ImguiSdl2RendererCleanupDefer(
        const ImguiSdl2RendererCleanupDefer&) = delete;
    void operator=(const ImguiSdl2RendererCleanupDefer&) = delete;

    ~ImguiSdl2RendererCleanupDefer() {
        ImGui_ImplSDLRenderer2_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
    }
};
