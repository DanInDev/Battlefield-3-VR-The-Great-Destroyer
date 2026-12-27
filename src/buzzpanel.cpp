#define XR_USE_GRAPHICS_API_D3D11
#include <windows.h>

#include <d3d11.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "buzzpanel.h"
#include "log.h"
#include "novrbox.h"

namespace buzzpanel {
namespace {

constexpr int kWidth = 1024;         // dots
constexpr float kScale = 1.7f;       // the words' size against the monitor box's
constexpr float kAcross = 1.0f;      // metres
constexpr float kAhead = 1.6f, kBelow = 0.28f;

novr::Words g_words;
float g_seconds = 0.0f;
bool g_wanted = false;
ULONGLONG g_from = 0;  // the first picture with it
XrSwapchain g_chain = XR_NULL_HANDLE;
XrCompositionLayerQuad g_quad{XR_TYPE_COMPOSITION_LAYER_QUAD};  // (kept: the handing over may still read it as the next frame begins)

// The words painted, rows from the top, blue first.
bool Paint(std::vector<uint32_t>& dots, int& height) {
    height = novrbox::Paint(nullptr, kWidth, kScale, g_words);
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = kWidth;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP map = dc && height > 0 ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (map) {
        const HGDIOBJ was = SelectObject(dc, map);
        novrbox::Paint(dc, kWidth, kScale, g_words);
        GdiFlush();
        const auto* from = static_cast<const uint32_t*>(bits);
        dots.assign(from, from + static_cast<size_t>(kWidth) * height);
        SelectObject(dc, was);
        DeleteObject(map);
    }
    if (dc)
        DeleteDC(dc);
    return map != nullptr;
}

bool Make(XrSession session, XrSpace head, ID3D11Device* device) {
    int height = 0;
    std::vector<uint32_t> dots;
    if (!Paint(dots, height))
        return false;
    uint32_t count = 0;
    xrEnumerateSwapchainFormats(session, 0, &count, nullptr);
    std::vector<int64_t> formats(count);
    xrEnumerateSwapchainFormats(session, count, &count, formats.data());
    int64_t format = 0;
    for (const int64_t f : {static_cast<int64_t>(DXGI_FORMAT_B8G8R8A8_UNORM_SRGB), static_cast<int64_t>(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)})
        if (!format && std::find(formats.begin(), formats.end(), f) != formats.end())
            format = f;
    if (!format)
        return false;
    for (uint32_t& d : dots) {
        d |= 0xFF000000u;
        if (format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
            d = (d & 0xFF00FF00u) | ((d & 0xFFu) << 16) | ((d >> 16) & 0xFFu);
    }
    XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    ci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
    ci.format = format;
    ci.sampleCount = ci.faceCount = ci.arraySize = ci.mipCount = 1;
    ci.width = kWidth;
    ci.height = static_cast<uint32_t>(height);
    if (XR_FAILED(xrCreateSwapchain(session, &ci, &g_chain))) {
        g_chain = XR_NULL_HANDLE;
        return false;
    }
    xrEnumerateSwapchainImages(g_chain, 0, &count, nullptr);
    std::vector<XrSwapchainImageD3D11KHR> images(count, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
    uint32_t index = 0;
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wait.timeout = 100000000;  // 0.1 s: never a longer stop for a message
    const bool got = XR_SUCCEEDED(xrEnumerateSwapchainImages(g_chain, count, &count, reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data()))) &&
                     XR_SUCCEEDED(xrAcquireSwapchainImage(g_chain, &acquire, &index)) && index < count && xrWaitSwapchainImage(g_chain, &wait) == XR_SUCCESS;
    if (got) {
        ID3D11DeviceContext* context = nullptr;
        device->GetImmediateContext(&context);
        context->UpdateSubresource(images[index].texture, 0, nullptr, dots.data(), kWidth * 4, 0);
        context->Release();
    }
    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    if (!got || XR_FAILED(xrReleaseSwapchainImage(g_chain, &release))) {
        xrDestroySwapchain(g_chain);
        g_chain = XR_NULL_HANDLE;
        return false;
    }
    g_quad = {XR_TYPE_COMPOSITION_LAYER_QUAD};
    g_quad.space = head;
    g_quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    g_quad.subImage.swapchain = g_chain;
    g_quad.subImage.imageRect = {{0, 0}, {kWidth, height}};
    g_quad.pose.orientation.w = 1.0f;
    g_quad.pose.position = {0.0f, -kBelow, -kAhead};
    g_quad.size = {kAcross, kAcross * static_cast<float>(height) / static_cast<float>(kWidth)};
    return true;
}

}  // namespace

void Show(const novr::Words& words, float seconds) {
    if (g_wanted)
        return;  // (one at a time: the first stays)
    g_words = words;
    g_seconds = seconds;
    g_from = 0;
    g_wanted = true;
}

const XrCompositionLayerBaseHeader* Layer(XrSession session, XrSpace head, ID3D11Device* device) {
    if (!g_wanted)
        return nullptr;
    const ULONGLONG now = GetTickCount64();
    if (!g_from) {
        if (g_chain != XR_NULL_HANDLE)
            xrDestroySwapchain(g_chain);  // (an earlier message's, long over)
        g_chain = XR_NULL_HANDLE;
        if (!Make(session, head, device)) {
            Log("Headset: a message for the player couldn't be put in the headset (its picture not made): it's in this log and in launch.log");
            g_wanted = false;
            return nullptr;
        }
        g_from = now;
    }
    if (static_cast<float>(now - g_from) > g_seconds * 1000.0f) {
        g_wanted = false;  // (its picture kept till the session ends: a small one, and the last frame's handing over may still use it)
        return nullptr;
    }
    return reinterpret_cast<const XrCompositionLayerBaseHeader*>(&g_quad);
}

void Drop() {
    g_wanted = false;
    g_chain = XR_NULL_HANDLE;  // (the session's own: gone with it)
}

}  // namespace buzzpanel
