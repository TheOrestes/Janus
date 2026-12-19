#pragma once

#include "RHI/D3D12/D3D12Common.h"

namespace JN::D3D12::Swapchain
{
	constexpr UINT				G_uiBufferCount = 2;
	constexpr DXGI_FORMAT		G_eFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

	void						Create(void* pHwnd, UINT uiWidth, UINT uiHeight);
	void						Destroy();
	void						Resize(UINT uiWidth, UINT uiHeight);	// no-op if the size is unchanged
	void						Present();

	UINT						GetCurrentBackBufferIndex();
	ID3D12Resource*				GetBackBuffer(UINT uiIndex);
	D3D12_CPU_DESCRIPTOR_HANDLE	GetRTV(UINT uiIndex);
}