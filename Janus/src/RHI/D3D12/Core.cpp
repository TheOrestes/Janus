#include "RHI/D3D12/Core.h"

#include <filesystem>

namespace JN::D3D12::Core
{
    IDXGIFactory6*      G_pFactory = nullptr;
    ID3D12Debug1*       G_pDebug   = nullptr;
    ID3D12Device*       G_pDevice  = nullptr;
    ID3D12CommandQueue* G_pCommandQueue = nullptr;
    ID3D12Fence*        G_pFence = nullptr;

    static DWORD        G_uiMessageCookie = 0; // handle for UnregisterMessageCallback
    static UINT64       G_uiFenceValue = 0;
    static HANDLE       G_hFenceEvent = nullptr;

    //-----------------------------------------------------------------------------------------------------------------
    static void EnableDebugLayer()
    {
        ID3D12Debug* pDebug0 = nullptr;
        JN_CHECK_HRESULT(D3D12GetDebugInterface(IID_PPV_ARGS(&pDebug0)));
        JN_CHECK_HRESULT(pDebug0->QueryInterface(IID_PPV_ARGS(&G_pDebug)));
        SafeRelease(pDebug0);

        G_pDebug->EnableDebugLayer();
        G_pDebug->SetEnableGPUBasedValidation(TRUE);
    }

    //-----------------------------------------------------------------------------------------------------------------
    static IDXGIAdapter1* PickAdapter()
    {
        IDXGIAdapter1* pAdapter = nullptr;
        JN_CHECK_HRESULT(G_pFactory->EnumAdapterByGpuPreference(
            0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&pAdapter)));

        DXGI_ADAPTER_DESC1 desc = {};
        pAdapter->GetDesc1(&desc);
        JN_LOG_INFO("GPU: {} ({} MB VRAM)",
                    std::filesystem::path(desc.Description).string(),
                    desc.DedicatedVideoMemory / (1024 * 1024));
        return pAdapter;
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void EnableBreakOnError()
    {
        ID3D12InfoQueue* pQueue = nullptr;
        JN_CHECK_HRESULT(G_pDevice->QueryInterface(IID_PPV_ARGS(&pQueue)));
        pQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
        pQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
        SafeRelease(pQueue);
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void CreateCommandQueue()
    {
        D3D12_COMMAND_QUEUE_DESC desc = {};
        desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

        JN_CHECK_HRESULT(G_pDevice->CreateCommandQueue(&desc, IID_PPV_ARGS(&G_pCommandQueue)));
        JN_LOG_DEBUG("Command Queue created...");
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void CreateFence()
    {
        JN_CHECK_HRESULT(G_pDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&G_pFence)));
        JN_LOG_DEBUG("Fence created...");

        G_hFenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        JN_CHECK(G_hFenceEvent != nullptr, "CreateEventW failed!");
    }

    //-----------------------------------------------------------------------------------------------------------------
    UINT64 SignalFence()
    {
        ++G_uiFenceValue;

        JN_CHECK_HRESULT(G_pCommandQueue->Signal(G_pFence, G_uiFenceValue));
        return G_uiFenceValue;
    }

    //-----------------------------------------------------------------------------------------------------------------
    void WaitForFence(UINT64 uiValue)
    {
	    if (G_pFence->GetCompletedValue() >= uiValue)
	    {
            return;
	    }

        JN_CHECK_HRESULT(G_pFence->SetEventOnCompletion(uiValue, G_hFenceEvent));
        WaitForSingleObject(G_hFenceEvent, INFINITE);
    }

    //-----------------------------------------------------------------------------------------------------------------
    void WaitIdle()
    {
        WaitForFence(SignalFence());
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void CALLBACK OnD3D12Message(D3D12_MESSAGE_CATEGORY, D3D12_MESSAGE_SEVERITY severity,
                                        D3D12_MESSAGE_ID id, LPCSTR pDescription, void*)
    {
        // The runtime itself (swapchain creation) calls the old CheckFeatureSupport twice; not our code, so drop it.
        if (id == D3D12_MESSAGE_ID_DEPRECATED_API) return;
        spdlog::level::level_enum level = spdlog::level::debug;
        switch (severity)
        {
            case D3D12_MESSAGE_SEVERITY_CORRUPTION: level = spdlog::level::critical; break;
            case D3D12_MESSAGE_SEVERITY_ERROR:      level = spdlog::level::err;      break;
            case D3D12_MESSAGE_SEVERITY_WARNING:    level = spdlog::level::warn;     break;
            case D3D12_MESSAGE_SEVERITY_INFO:       level = spdlog::level::info;     break;
            default:                                break;
        }
        G_pD3D12Logger->log(level, "{}", pDescription);
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void RouteDebugMessagesToLogger()
    {
        ID3D12InfoQueue1* pQueue = nullptr;
        JN_CHECK_HRESULT(G_pDevice->QueryInterface(IID_PPV_ARGS(&pQueue)));
        JN_CHECK_HRESULT(pQueue->RegisterMessageCallback(
            OnD3D12Message, D3D12_MESSAGE_CALLBACK_FLAG_NONE, nullptr, &G_uiMessageCookie));
        SafeRelease(pQueue);
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void RequireEnhancedBarriers()
    {
        D3D12_FEATURE_DATA_D3D12_OPTIONS12 options12 = {};
        // Device16 clamps reported caps to our Agility SDK version (D3D12_SDK_VERSION matches the exe's D3D12SDKVersion export).
        ID3D12Device16* pDevice16 = nullptr;
        JN_CHECK_HRESULT(G_pDevice->QueryInterface(IID_PPV_ARGS(&pDevice16)));
        JN_CHECK_HRESULT(pDevice16->CheckFeatureSupport1(
            D3D12_FEATURE_D3D12_OPTIONS12, &options12, sizeof(options12), D3D12_SDK_VERSION));
        SafeRelease(pDevice16);
        JN_CHECK(options12.EnhancedBarriersSupported,
                 "Enhanced Barriers not supported: check the Agility SDK export/D3D12 folder and the GPU driver");
        JN_LOG_INFO("Enhanced Barriers: supported");
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Init()
    {
        EnableDebugLayer();

        JN_CHECK_HRESULT(CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&G_pFactory)));

        IDXGIAdapter1* pAdapter = PickAdapter();
        JN_CHECK_HRESULT(D3D12CreateDevice(pAdapter, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&G_pDevice)));

        RouteDebugMessagesToLogger();
        RequireEnhancedBarriers();
        EnableBreakOnError();

        CreateCommandQueue();
        CreateFence();

        SafeRelease(pAdapter);
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Shutdown()
    {
        WaitIdle();
        
    	CloseHandle(G_hFenceEvent);
        G_hFenceEvent = nullptr;
        SafeRelease(G_pFence);

        SafeRelease(G_pCommandQueue);

        ID3D12DebugDevice* pDebugDevice = nullptr;
        if (SUCCEEDED(G_pDevice->QueryInterface(IID_PPV_ARGS(&pDebugDevice))))
        {
            pDebugDevice->ReportLiveDeviceObjects(D3D12_RLDO_DETAIL | D3D12_RLDO_IGNORE_INTERNAL);
        }
        SafeRelease(pDebugDevice);

        ID3D12InfoQueue1* pQueue = nullptr;
        if (SUCCEEDED(G_pDevice->QueryInterface(IID_PPV_ARGS(&pQueue))))
        {
            pQueue->UnregisterMessageCallback(G_uiMessageCookie);
        }
        SafeRelease(pQueue);

        SafeRelease(G_pDevice);
        SafeRelease(G_pFactory);
        SafeRelease(G_pDebug);
    }
}
