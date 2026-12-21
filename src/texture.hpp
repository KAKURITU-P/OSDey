#pragma once
#include "osd.hpp"
#include <openvr.h>
#include <d3d11.h>
#include <utility>

namespace osdey {
class OverlayTexture {
    ID3D11Device* device{};
    ID3D11DeviceContext* context{};
    ID3D11Texture2D* frames[2]{};
    int columns = 0, rows = 0, next = 0;
    bool fallback = false;
    void releaseFrames() {
        for (auto& frame : frames) {
            if (frame) frame->Release();
            frame = nullptr;
        }
    }
public:
    explicit OverlayTexture(bool raw = false) : fallback(raw) {}
    bool usesRaw() const { return fallback; }
    OverlayTexture(const OverlayTexture&) = delete;
    ~OverlayTexture() {
        releaseFrames();
        if (context) context->Release();
        if (device) device->Release();
    }
    bool init(int adapter, bool software = false) {
        IDXGIFactory* factory{};
        IDXGIAdapter* gpu{};
        if (!software) {
            if (adapter < 0 || FAILED(CreateDXGIFactory(__uuidof(IDXGIFactory),
                reinterpret_cast<void**>(&factory)))) return false;
            auto hr = factory->EnumAdapters(adapter,&gpu);
            factory->Release();
            if (FAILED(hr)) return false;
        }
        auto hr = D3D11CreateDevice(gpu,software ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_UNKNOWN,
            nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context);
        if (gpu) gpu->Release();
        return SUCCEEDED(hr);
    }
    ID3D11Texture2D* upload(const std::vector<std::uint32_t>& pixels,int h,int w = width) {
        if (!device || w<=0 || h<=0 || pixels.size() != size_t(w)*size_t(h)) return nullptr;
        if (rows != h || columns != w) {
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width = w;
            desc.Height = h;
            desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
            desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
            releaseFrames();
            rows = 0;
            for (auto& frame : frames)
                if (FAILED(device->CreateTexture2D(&desc,nullptr,&frame))) return nullptr;
            rows = h;
            columns = w;
        }
        auto frame = frames[next];
        next ^= 1;
        context->UpdateSubresource(frame,0,nullptr,pixels.data(),w*4,0);
        context->Flush();
        return SUCCEEDED(device->GetDeviceRemovedReason()) ? frame : nullptr;
    }
    vr::EVROverlayError submit(vr::IVRSystem* system,vr::IVROverlay* osd,vr::VROverlayHandle_t id,
                              std::vector<std::uint32_t>& pixels,int h,int w = width) {
        if (!fallback) {
            if (!device) {
                int32_t index = -1;
                system->GetDXGIOutputInfo(&index);
                init(index);
            }
            if (auto frame = upload(pixels,h,w)) {
                vr::Texture_t texture{frame,vr::TextureType_DirectX,vr::ColorSpace_Gamma};
                auto err = osd->SetOverlayTexture(id,&texture);
                if (err == vr::VROverlayError_None) return err;
            }
            fallback = true;
        }
        return osd->SetOverlayRaw(id,pixels.data(),w,h,4);
    }
};
}
