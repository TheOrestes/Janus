#include "RHI/D3D12/Frame.h"
#include "RHI/D3D12/Core.h"
#include "RHI/D3D12/Swapchain.h"
#include "RHI/D3D12/Pipeline.h"

namespace JN::D3D12::Frame
{
    static ID3D12CommandAllocator*     G_arrAllocators[G_uiFrameCount]  = {};
    static UINT64                      G_arrFenceValues[G_uiFrameCount] = {}; // 0 = slot never used
    static ID3D12GraphicsCommandList7* G_pCommandList = nullptr;
    static UINT                        G_uiFrameIndex = 0; // which frame slot is next, cycles 0..G_uiFrameCount-1

    //-----------------------------------------------------------------------------------------------------------------
    void Init()
    {
        for (UINT i = 0; i < G_uiFrameCount; ++i)
        {
            JN_CHECK_HRESULT(Core::G_pDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&G_arrAllocators[i])));
        }

        JN_LOG_DEBUG("Command Allocators created...");

        JN_CHECK_HRESULT(Core::G_pDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, G_arrAllocators[0], nullptr, IID_PPV_ARGS(&G_pCommandList)));
        JN_CHECK_HRESULT(G_pCommandList->Close()); // lists are born open, we reset one at the start of each frame

        JN_LOG_DEBUG("Command List created...");
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Shutdown()
    {
        SafeRelease(G_pCommandList);
        for (UINT i = 0; i < G_uiFrameCount; ++i)
        {
            SafeRelease(G_arrAllocators[i]);
        }
    }

    //-----------------------------------------------------------------------------------------------------------------
    static void TransitionBackBuffer(ID3D12Resource* pBuffer, bool bToRenderTarget)
    {
        D3D12_TEXTURE_BARRIER barrier = {};
        barrier.SyncBefore   = bToRenderTarget ? D3D12_BARRIER_SYNC_NONE            : D3D12_BARRIER_SYNC_RENDER_TARGET;
        barrier.SyncAfter    = bToRenderTarget ? D3D12_BARRIER_SYNC_RENDER_TARGET   : D3D12_BARRIER_SYNC_NONE;
        barrier.AccessBefore = bToRenderTarget ? D3D12_BARRIER_ACCESS_NO_ACCESS     : D3D12_BARRIER_ACCESS_RENDER_TARGET;
        barrier.AccessAfter  = bToRenderTarget ? D3D12_BARRIER_ACCESS_RENDER_TARGET : D3D12_BARRIER_ACCESS_NO_ACCESS;
        barrier.LayoutBefore = bToRenderTarget ? D3D12_BARRIER_LAYOUT_PRESENT       : D3D12_BARRIER_LAYOUT_RENDER_TARGET;
        barrier.LayoutAfter  = bToRenderTarget ? D3D12_BARRIER_LAYOUT_RENDER_TARGET : D3D12_BARRIER_LAYOUT_PRESENT;
        barrier.pResource    = pBuffer;
        barrier.Subresources.IndexOrFirstMipLevel = 0xffffffff; // all subresources

        D3D12_BARRIER_GROUP group = {};
        group.Type             = D3D12_BARRIER_TYPE_TEXTURE;
        group.NumBarriers      = 1;
        group.pTextureBarriers = &barrier;
        G_pCommandList->Barrier(1, &group);
    }

    //-----------------------------------------------------------------------------------------------------------------
    void RenderFrame()
    {
        const UINT uiSlot = G_uiFrameIndex;
        Core::WaitForFence(G_arrFenceValues[uiSlot]); // has the GPU finished this slot's last frame?

        JN_CHECK_HRESULT(G_arrAllocators[uiSlot]->Reset());
        JN_CHECK_HRESULT(G_pCommandList->Reset(G_arrAllocators[uiSlot], nullptr));

        const UINT uiBuffer = Swapchain::GetCurrentBackBufferIndex();
        ID3D12Resource* pBackBuffer = Swapchain::GetBackBuffer(uiBuffer);

        TransitionBackBuffer(pBackBuffer, true);

        const D3D12_CPU_DESCRIPTOR_HANDLE rtv = Swapchain::GetRTV(uiBuffer);
        constexpr float arrClearColor[4] = { 0.1f, 0.2f, 0.4f, 1.0f };
        G_pCommandList->ClearRenderTargetView(rtv, arrClearColor, 0, nullptr);

        // viewport and scissor are NOT in the PSO. Sizing them from the back buffer's own
    	// desc means a resize (B4) needs no new PSO and no extra state.
		const D3D12_RESOURCE_DESC bbDesc = pBackBuffer->GetDesc();
        const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, static_cast<float>(bbDesc.Width), static_cast<float>(bbDesc.Height), 0.0f, 1.0f };
        const D3D12_RECT     scissor = { 0, 0, static_cast<LONG>(bbDesc.Width), static_cast<LONG>(bbDesc.Height) };
        
        // Concept 1: PSO and root signature are the "created once" objects; we only BIND them each frame.
        G_pCommandList->SetPipelineState(Pipeline::GetPSO());
        G_pCommandList->SetGraphicsRootSignature(Pipeline::GetRootSignature());
        
        // Concept 4: Reset cleared all of this, so all of it must be set again every frame.
        G_pCommandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);                    // where output goes
        G_pCommandList->RSSetViewports(1, &viewport);                                   // NDC -> pixels
        G_pCommandList->RSSetScissorRects(1, &scissor);                                 // an empty rect would cut every pixel, with no error
        G_pCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);    // exact topology; the PSO only holds the type
        G_pCommandList->DrawInstanced(3, 1, 0, 0);                                      // 3 vertices; SV_Vert

        TransitionBackBuffer(pBackBuffer, false);

        JN_CHECK_HRESULT(G_pCommandList->Close());
        ID3D12CommandList* arrLists[] = { G_pCommandList };
        Core::G_pCommandQueue->ExecuteCommandLists(1, arrLists);

        G_arrFenceValues[uiSlot] = Core::SignalFence(); // tag the slot: "free once the GPU reaches this"
        Swapchain::Present();

        G_uiFrameIndex = (uiSlot + 1) % G_uiFrameCount;
    }
}
