#pragma once

#include "RHI/D3D12/D3D12Common.h"

#include <dxcapi.h>

namespace JN::D3D12::Shader
{
    void Init();
    void Shutdown();

    // Compiles one entry point of an HLSL file under Assets/ and returns the validated,
    // signed DXIL, or nullptr on failure (errors are logged). The caller owns the
    // blob: SafeRelease it AFTER CreateGraphicsPipelineState has returned.
    IDxcBlob* Compile(const char* szAssetName, const wchar_t* wszEntry, const wchar_t* wszTarget);
}