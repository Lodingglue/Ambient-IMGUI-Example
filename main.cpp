#include <android/log.h>

#include "imgui.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_android.h"
#include <EGL/egl.h>
#include "stub.h"

#define LOG_TAG "FPSMod"
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)

static bool g_imguiInitialized = false;
static void* g_lastContext = nullptr;


bool OnTouch(const TouchEvent* ev) {
    if (!g_imguiInitialized) return false;

    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(ev->x, ev->y);

    switch (ev->action) {
        case 0: io.AddMouseButtonEvent(0, true); break;
        case 1: io.AddMouseButtonEvent(0, false); break;
        case 2: break;
    }

    return io.WantCaptureMouse;
}


void SetupImGuiIfReady() {
    void* ctx = GetGLContextPointer();

    if (!ctx) return;

    if (g_lastContext != ctx) {
        LOGD("EGL context changed → resetting ImGui");

        if (g_imguiInitialized) {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplAndroid_Shutdown();
            ImGui::DestroyContext();
            g_imguiInitialized = false;
        }

        g_lastContext = ctx;
    }

    if (g_imguiInitialized) return;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.FontGlobalScale = 1.4f;

    ImGui_ImplAndroid_Init();
    ImGui_ImplOpenGL3_Init("#version 300 es");

    g_imguiInitialized = true;

    LOGD("ImGui initialized (valid EGL context)");
}


void OnRender() {
    SetupImGuiIfReady();

    if (!g_imguiInitialized) return;

    EGLDisplay dpy = eglGetCurrentDisplay();
    EGLSurface surf = eglGetCurrentSurface(EGL_DRAW);

    EGLint w = 0, h = 0;
    if (dpy != EGL_NO_DISPLAY && surf != EGL_NO_SURFACE) {
        eglQuerySurface(dpy, surf, EGL_WIDTH, &w);
        eglQuerySurface(dpy, surf, EGL_HEIGHT, &h);
    }

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)w, (float)h);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(w, h);
    ImGui::NewFrame();

    ImGui::Begin("FPS Monitor");
    ImGui::Text("FPS: %.1f", GetCurrentFPS());
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}


__attribute__((constructor))
void init() {
    LOGD("FPS Mod init");

    RenderAPI::Register(OnRender);
    TouchAPI::RegisterCallback(OnTouch);
}