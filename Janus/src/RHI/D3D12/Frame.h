#pragma once

#include "RHI/D3D12/D3D12Common.h"

namespace JN::D3D12::Frame
{
	constexpr UINT G_uiFrameCount = 2;

	void Init();
	void Shutdown();
	void RenderFrame();
}
