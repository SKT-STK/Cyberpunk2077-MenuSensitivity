#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <RED4ext/RED4ext.hpp>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <string>

#pragma comment(lib, "User32.lib")

typedef uint64_t QWORD;

namespace {
RED4ext::v1::PluginHandle g_handle;
const RED4ext::v1::Sdk* g_sdk = nullptr;
HMODULE g_module = nullptr;

std::atomic<bool> g_cursorVisible{false};
std::atomic<unsigned> g_scale{100};
float g_restX = 0.0f;
float g_restY = 0.0f;

decltype(&GetRawInputData) g_origData = nullptr;
decltype(&GetRawInputBuffer) g_origBuffer = nullptr;
void* g_dataTarget = nullptr;
void* g_bufferTarget = nullptr;

LONG ScaleAxis(LONG aDelta, float* aRest) {
  const float value = static_cast<float>(aDelta) * (float)(g_scale.load() / 100.f) + *aRest;
  const float whole = std::trunc(value);
  *aRest = value - whole;
  return static_cast<LONG>(whole);
}

void Scale(RAWINPUT* aInput, const char* aSource, std::atomic<bool>* aSeen) {
  if (aInput->header.dwType != RIM_TYPEMOUSE)
    return;

  if (!(*aSeen).exchange(true))
    g_sdk->logger->InfoF(g_handle, "Mouse input arrives via %s, flags=0x%X", aSource, aInput->data.mouse.usFlags);

  if ((aInput->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) || !g_cursorVisible.load())
    return;

  static std::atomic<bool> logged{false};
  if (!logged.exchange(true))
    g_sdk->logger->InfoF(g_handle, "Scaling mouse input via %s", aSource);

  (*aInput).data.mouse.lLastX = ScaleAxis(aInput->data.mouse.lLastX, &g_restX);
  (*aInput).data.mouse.lLastY = ScaleAxis(aInput->data.mouse.lLastY, &g_restY);
}

UINT WINAPI DetourData(HRAWINPUT aRaw, UINT aCommand, LPVOID aData, PUINT aSize, UINT aHeaderSize) {
  static std::atomic<bool> seen{false};
  const UINT result = g_origData(aRaw, aCommand, aData, aSize, aHeaderSize);
  if (aData && aCommand == RID_INPUT && result != static_cast<UINT>(-1) && result >= sizeof(RAWINPUTHEADER))
    Scale(static_cast<RAWINPUT*>(aData), "GetRawInputData", &seen);
  return result;
}

UINT WINAPI DetourBuffer(PRAWINPUT aData, PUINT aSize, UINT aHeaderSize) {
  static std::atomic<bool> seen{false};
  const UINT count = g_origBuffer(aData, aSize, aHeaderSize);
  if (aData && count != static_cast<UINT>(-1)) {
    PRAWINPUT input = aData;
    for (UINT i = 0; i < count; ++i, input = NEXTRAWINPUTBLOCK(input))
      Scale(input, "GetRawInputBuffer", &seen);
  }
  return count;
}

std::filesystem::path PluginDir() {
  wchar_t path[MAX_PATH]{};
  GetModuleFileNameW(g_module, path, MAX_PATH);
  return std::filesystem::path(path).parent_path();
}

bool Hook(const char* aName, void* aDetour, void** aOriginal, void** aTarget) {
  *aTarget = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"user32.dll"), aName));
  const bool ok = *aTarget && g_sdk->hooking->Attach(g_handle, *aTarget, aDetour, aOriginal);
  g_sdk->logger->InfoF(g_handle, "Hook %s: %s", aName, ok ? "ok" : "FAILED");
  return ok;
}

void SetCursorVisible(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, void*, int64_t) {
  bool visible = false;
  RED4ext::GetParameter(aFrame, &visible);
  (*aFrame).code++;
  if (g_cursorVisible.exchange(visible) != visible)
    g_sdk->logger->InfoF(g_handle, "Cursor visible=%d", visible ? 1 : 0);
}

void SetScale(RED4ext::IScriptable*, RED4ext::CStackFrame* aFrame, void*, int64_t) {
  unsigned scale = 100;
  RED4ext::GetParameter(aFrame, &scale);
  (*aFrame).code++;
  if (scale >= 1 && scale <= 200)
    g_scale.store(scale);
  g_sdk->logger->InfoF(g_handle, "Scale=%d", g_scale.load());
}

void RegisterTypes() {}

void Register(const char* aName, RED4ext::ScriptingFunction_t<void*> aHandler, const char* aType, const char* aParam) {
  auto func = RED4ext::CGlobalFunction::Create(aName, aName, aHandler);
  (*func).flags = {.isNative = true, .isStatic = true};
  func->AddParam(aType, aParam);
  RED4ext::CRTTISystem::Get()->RegisterFunction(func);
}

void PostRegisterTypes() {
  Register("MenuSens_SetCursorVisible", &SetCursorVisible, "Bool", "visible");
  Register("MenuSens_SetScale", &SetScale, "Uint32", "scale");
}
} // namespace

BOOL APIENTRY DllMain(HMODULE aModule, DWORD aReason, LPVOID) {
  if (aReason == DLL_PROCESS_ATTACH)
    g_module = aModule;
  return TRUE;
}

RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle aHandle, RED4ext::v1::EMainReason aReason, const RED4ext::v1::Sdk* aSdk) {
  switch (aReason) {
  case RED4ext::v1::EMainReason::Load: {
    g_handle = aHandle;
    g_sdk = aSdk;

    auto rtti = RED4ext::CRTTISystem::Get();
    rtti->AddRegisterCallback(RegisterTypes);
    rtti->AddPostRegisterCallback(PostRegisterTypes);

    const auto script = (PluginDir() / L"MenuSensitivity.reds").wstring();
    aSdk->scripts->Add(aHandle, script.c_str());

    Hook("GetRawInputData", reinterpret_cast<void*>(&DetourData), reinterpret_cast<void**>(&g_origData), &g_dataTarget);
    Hook("GetRawInputBuffer", reinterpret_cast<void*>(&DetourBuffer), reinterpret_cast<void**>(&g_origBuffer), &g_bufferTarget);
    break;
  }
  case RED4ext::v1::EMainReason::Unload: {
    if (g_dataTarget)
      aSdk->hooking->Detach(aHandle, g_dataTarget);
    if (g_bufferTarget)
      aSdk->hooking->Detach(aHandle, g_bufferTarget);
    break;
  }
  }
  return true;
}

RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* aInfo) {
  (*aInfo).name = L"MenuSensitivity";
  (*aInfo).author = L"MenuSensitivity";
  (*aInfo).version = RED4EXT_V1_SEMVER(0, 1, 0);
  (*aInfo).runtime = RED4EXT_V1_RUNTIME_VERSION_INDEPENDENT;
  (*aInfo).sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports() {
  return RED4EXT_API_VERSION_1;
}
