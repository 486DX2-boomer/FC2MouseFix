// FC2MouseFix - two fixes for Far Cry 2's mouse, both set from the Mod Configuration Menu.
//
//   Mouse sensitivity scale   a percentage applied on top of the game's own sensitivity slider, so
//                             a high-DPI mouse can go below the slowest setting the game offers
//   Smooth menu cursor        the menu cursor follows slow and diagonal movement instead of
//                             snapping to the horizontal and vertical axes
//
// Addresses below are Steam Dunia.dll (fc2_103_uplay); every site is found by byte pattern, so the
// GOG build works too.
#include "fcse_api.h"

#include <windows.h>

#include <cmath>
#include <cstdint>

namespace {
    const FCSE_PluginAPI* g_api = nullptr;

    // ==========================================================================================
    // Sensitivity scale
    // ==========================================================================================
    //
    // Every <MouseFilter> in config\inputactionmapcommon.xml - on foot, in a vehicle, on a mounted
    // gun, the free camera - is a CActionMapCurveFilter. Its per-frame step (0x105FF610) takes the
    // length of the mouse movement, runs it through the mouse look curve, then rebuilds each axis:
    //
    //     105FF774  movss  xmm1, [edi+0Ch]   ; maxOutput
    //     105FF779  divss  xmm0, xmm2        ; axis / length
    //     105FF77D  mulss  xmm0, [edi+10h]   ; * the filter's sensitivity
    //     105FF782  mulss  xmm0, xmm4        ; * the curved length
    //     105FF786  movaps xmm7, xmm0        ; <- the axis's final value, before the maxOutput clamp
    //
    // Scaling xmm0 at 105FF786 scales the look after everything the game applies, its own slider
    // included, since the result is a plain product. The menus have no MouseFilter, so the menu
    // cursor is untouched. Pad filters share the code; the filter's id at +0x04, CRC-32 of
    // "MouseFilter", tells the mouse's apart.
    constexpr uint32_t kMouseFilterId = 0xDE7832DA;

    // The movaps, four bytes into the match.
    constexpr ptrdiff_t kAxisFinished = 4;

    FCSE::Relocation<uint8_t*> g_axisFinished{
        FCSE::Pattern("F3 0F 59 C4 0F 28 F8 0F 54 FD 0F 2F F9 76")};

    float g_sensitivityScale = 1.0f;

    void AxisFinishedHandler(FCSE_MidHookContext* ctx) {
        if (*reinterpret_cast<const uint32_t*>(ctx->edi + 4) != kMouseFilterId) {
            return;
        }
        ctx->xmm0.f32[0] *= g_sensitivityScale;
    }

    void OnSensitivityChanged(const FCSE_SettingValue* value, void* /*userdata*/) {
        g_sensitivityScale = static_cast<float>(value->asSlider) / 100.0f;
        FCSE::Logf("FC2MouseFix: sensitivity scale %d%%", value->asSlider);
    }

    void InstallSensitivityScale() {
        if (!g_axisFinished) {
            g_api->Log("FC2MouseFix: the mouse filter was not found in this build - sensitivity "
                       "scale disabled");
            return;
        }
        if (g_api->MidHook(g_axisFinished.get() + kAxisFinished, &AxisFinishedHandler)) {
            g_api->Log("FC2MouseFix: sensitivity scale installed");
        }
    }

    // ==========================================================================================
    // Menu cursor
    // ==========================================================================================
    //
    // 0x104EFAD0 moves the menu cursor by speed (+0x88) x axis x frame time, then truncates each
    // axis to whole pixels:
    //
    //     104EFB42  cvttss2si ecx, xmm4   ; x pixels
    //     104EFB6D  cvttss2si edx, xmm0   ; y pixels
    //
    // Whatever falls below a pixel in one frame is thrown away. The menus run at well over a
    // thousand frames a second, so nearly every frame's movement is under a pixel. A diagonal move
    // splits its length between the two axes and loses more than a straight one, which is why the
    // cursor snaps to the axes. Each axis now carries its dropped fraction into the next frame.
    //
    // UFCP ships the same fix (from FC2JackalFix). Two carries on one value would double the
    // fraction, so this one stands aside when UFCP is loaded.
    constexpr ptrdiff_t kXTruncated = 19;
    constexpr ptrdiff_t kYTruncated = 11;

    FCSE::Relocation<uint8_t*> g_cursorX{FCSE::Pattern(
        "F3 0F 10 86 88 00 00 00 0F 28 E0 F3 0F 59 E2 F3 0F 59 E3 F3 0F 2C CC")};
    FCSE::Relocation<uint8_t*> g_cursorY{FCSE::Pattern(
        "F3 0F 59 C1 F3 0F 59 C3 C1 E8 10 F3 0F 2C D0 66 2B C2")};

    bool g_smoothCursor = true;

    float CarryFraction(float delta, float& fraction) {
        if (!g_smoothCursor) {
            fraction = 0.0f;
            return delta;
        }
        const float total = delta + fraction;
        fraction = total - std::trunc(total);
        return total;
    }

    void CursorXHandler(FCSE_MidHookContext* ctx) {
        static float fraction = 0.0f;
        ctx->xmm4.f32[0] = CarryFraction(ctx->xmm4.f32[0], fraction);
    }

    void CursorYHandler(FCSE_MidHookContext* ctx) {
        static float fraction = 0.0f;
        ctx->xmm0.f32[0] = CarryFraction(ctx->xmm0.f32[0], fraction);
    }

    void OnSmoothCursorChanged(const FCSE_SettingValue* value, void* /*userdata*/) {
        g_smoothCursor = value->asCheckbox;
        FCSE::Logf("FC2MouseFix: smooth menu cursor %s", g_smoothCursor ? "on" : "off");
    }

    void InstallMenuCursor() {
        if (GetModuleHandleA("UFCP.dll") != nullptr) {
            g_api->Log("FC2MouseFix: UFCP is loaded and already smooths the menu cursor - leaving "
                       "it to UFCP");
            return;
        }
        if (!g_cursorX || !g_cursorY) {
            g_api->Log("FC2MouseFix: the menu cursor was not found in this build - smooth menu "
                       "cursor disabled");
            return;
        }
        if (g_api->MidHook(g_cursorX.get() + kXTruncated, &CursorXHandler) &&
            g_api->MidHook(g_cursorY.get() + kYTruncated, &CursorYHandler)) {
            g_api->Log("FC2MouseFix: smooth menu cursor installed");
        }
    }
}

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    g_api = api;

    if (api->apiVersion != FCSE_API_VERSION) {
        return false;
    }
    if (!FCSE::Bind(api)) {
        api->Log("FC2MouseFix: this FCSE predates the address library (API v5) - not loaded");
        return false;
    }

    InstallSensitivityScale();

    // Slider: a percentage of the game's own sensitivity, so halfway is half as fast.
    static const FCSE_Setting settings[] = {
        {"Mouse sensitivity scale", FCSE_SLIDER(100), &OnSensitivityChanged, nullptr, nullptr, 0, 1,
         100},
        {"Smooth menu cursor", FCSE_CHECKBOX(true), &OnSmoothCursorChanged, nullptr},
    };
    api->RegisterSettings("FC2MouseFix", settings, sizeof(settings) / sizeof(settings[0]));

    return true;
}

// Every plugin has loaded by now, so whether UFCP is present can be answered here and not in
// FCSE_Load, where plugins that load later are still missing. The menus come later still.
extern "C" __declspec(dllexport) void FCSE_OnRegisterFunctions(const FCSE_PluginAPI* /*api*/) {
    InstallMenuCursor();
}
