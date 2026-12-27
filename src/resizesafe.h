#pragma once

// The game's picture given another size (IDXGISwapChain::ResizeBuffers, from the hook in d3d11_hook.cpp).
//
// The call fails with DXGI_ERROR_INVALID_CALL while anything still holds the old picture, and the game's answer to that is a box, "DirectX Error", and its end. Its drawing thread
// does the change as one of its queued jobs, so it can come at any place in a frame. What the mod keeps till a frame's end is let go before it (overlay::BeforeResize); should
// something hold the picture all the same, the picture is taken off the pipeline, the card told to finish with it, and the change asked for again.
// Another program's overlay may be what holds it: EA's (IGO32.dll) lets go of the picture at a change only while it knows which picture chain is the game's, forgets that at the end of ANY
// picture chain in the program, and learns it again from the next Present (d3d11_hook.cpp DropProbe). So the last way is a Present that only tests, and the change asked for a third time.

#include <d3d11.h>
#include <dxgi.h>

namespace resizesafe {

enum class Did { kAtOnce, kAgain, kAfterKnock, kRefused };

// The picture off the pipeline, and the card told to finish with it. False: the device can't be had.
inline bool TakeOff(IDXGISwapChain* swap) {
    ID3D11Device* device = nullptr;
    if (FAILED(swap->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) || !device)
        return false;
    ID3D11DeviceContext* ctx = nullptr;
    device->GetImmediateContext(&ctx);
    device->Release();
    if (!ctx)
        return false;
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    ID3D11ShaderResourceView* none[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT] = {};
    ctx->PSSetShaderResources(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, none);
    ctx->Flush();
    ctx->Release();
    return true;
}

// knock: a Present, showing nothing, through every program's hooks; false: it failed, and the change isn't asked for a third time.
template <class Change, class Knock>
HRESULT Do(IDXGISwapChain* swap, const Change& change, const Knock& knock, Did& did) {
    did = Did::kAtOnce;
    HRESULT hr = change();
    if (hr != DXGI_ERROR_INVALID_CALL)
        return hr;
    did = Did::kRefused;
    if (!TakeOff(swap))
        return hr;
    hr = change();
    if (SUCCEEDED(hr)) {
        did = Did::kAgain;
        return hr;
    }
    if (hr != DXGI_ERROR_INVALID_CALL || !knock() || !TakeOff(swap))
        return hr;
    hr = change();
    if (SUCCEEDED(hr))
        did = Did::kAfterKnock;
    return hr;
}

template <class Change>
HRESULT Do(IDXGISwapChain* swap, const Change& change, Did& did) {
    return Do(swap, change, [] { return false; }, did);
}

}  // namespace resizesafe
