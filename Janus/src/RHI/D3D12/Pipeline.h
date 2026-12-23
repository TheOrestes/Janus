#pragma once

#include "D3D12Common.h"

namespace JN::D3D12::Pipeline
{
	void Init();
	void Shutdown();
	
	ID3D12RootSignature * GetRootSignature();
	ID3D12PipelineState * GetPSO();
}