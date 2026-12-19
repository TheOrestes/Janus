
#include "RHI/D3D12/Swapchain.h"
#include "RHI/D3D12/Core.h"

namespace JN::D3D12::Swapchain
{
	static IDXGISwapChain3*         G_pSwapchain = nullptr;
    static ID3D12DescriptorHeap*    G_pRtvHeap = nullptr;
    static ID3D12Resource*          G_pBackBuffers[G_uiBufferCount] = {};
    static UINT                     G_uiRtvSize = 0;                            // bytes between two RTV descriptors, set by the driver!
    static UINT                     G_uiWidth = 0;
    static UINT                     G_uiHeight = 0;

    //-----------------------------------------------------------------------------------------------------------------
    static void CreateRtvHeap()
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        heapDesc.NumDescriptors = G_uiBufferCount;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE; // RTV heaps are never shader-visible
        JN_CHECK_HRESULT(Core::G_pDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&G_pRtvHeap)));

        JN_LOG_DEBUG("Descriptor Heap RTV created...");

        G_uiRtvSize = Core::G_pDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void FetchBackbuffers()
    {
        for (UINT i = 0; i < G_uiBufferCount; ++i)
        {
            JN_CHECK_HRESULT(G_pSwapchain->GetBuffer(i, IID_PPV_ARGS(&G_pBackBuffers[i])));
            Core::G_pDevice->CreateRenderTargetView(G_pBackBuffers[i], nullptr, GetRTV(i));
        }
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Create(void* pHwnd, UINT uiWidth, UINT uiHeight)
    {
        DXGI_SWAP_CHAIN_DESC1 desc = {};
        desc.Width = uiWidth;
        desc.Height = uiHeight;
        desc.Format = G_eFormat;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = G_uiBufferCount;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        IDXGISwapChain1* pSwapchain1 = nullptr;
        JN_CHECK_HRESULT(Core::G_pFactory->CreateSwapChainForHwnd(Core::G_pCommandQueue, static_cast<HWND>(pHwnd), &desc, nullptr, nullptr, &pSwapchain1));
        JN_CHECK_HRESULT(pSwapchain1->QueryInterface(IID_PPV_ARGS(&G_pSwapchain)));
        SafeRelease(pSwapchain1);

        JN_LOG_DEBUG("Swapchain created...");

        JN_CHECK_HRESULT(Core::G_pFactory->MakeWindowAssociation(static_cast<HWND>(pHwnd), DXGI_MWA_NO_ALT_ENTER));

        G_uiWidth = uiWidth;
        G_uiHeight = uiHeight;

        CreateRtvHeap();
        FetchBackbuffers();
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Present()
    {
        JN_CHECK_HRESULT(G_pSwapchain->Present(1, 0));
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Resize(UINT uiWidth, UINT uiHeight)
    {
        if (uiWidth == G_uiWidth && uiHeight == G_uiHeight)
            return;

        Core::WaitIdle();  // the GPU may still be drawing into the old buffers

        for (UINT i = 0 ; i < G_uiBufferCount ; ++i)
        {
            SafeRelease(G_pBackBuffers[i]);
        }

        JN_CHECK_HRESULT(G_pSwapchain->ResizeBuffers(G_uiBufferCount, uiWidth, uiHeight, G_eFormat, 0));
        G_uiWidth = uiWidth;
        G_uiHeight = uiHeight;

        FetchBackbuffers();
        JN_LOG_DEBUG("Swapchain resized to {}x{}", uiWidth, uiHeight);
    }

    //-----------------------------------------------------------------------------------------------------------------
    UINT GetCurrentBackBufferIndex()
    {
        return G_pSwapchain->GetCurrentBackBufferIndex();
    }

    //-----------------------------------------------------------------------------------------------------------------
    ID3D12Resource* GetBackBuffer(UINT uiIndex)
    {
        return G_pBackBuffers[uiIndex];
    }
    //-----------------------------------------------------------------------------------------------------------------
    D3D12_CPU_DESCRIPTOR_HANDLE GetRTV(UINT uiIndex)
    {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = G_pRtvHeap->GetCPUDescriptorHandleForHeapStart();
        handle.ptr += static_cast<SIZE_T>(uiIndex) * G_uiRtvSize;
        return handle;
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Destroy()
    {
        for (UINT i = 0; i < G_uiBufferCount; ++i)
        {
            SafeRelease(G_pBackBuffers[i]);
        }
        SafeRelease(G_pRtvHeap);

        SafeRelease(G_pSwapchain);
    }
}
