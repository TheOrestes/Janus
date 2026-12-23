#include "RHI/D3D12/Pipeline.h"
#include "RHI/D3D12/Core.h"
#include "RHI/D3D12/Shader.h"
#include "RHI/D3D12/Swapchain.h"

namespace JN::D3D12::Pipeline
{
	static ID3D12RootSignature* G_pRootSignature = nullptr;
	static ID3D12PipelineState* G_pPSO = nullptr;

	//-----------------------------------------------------------------------------------------------------------------
	static void CreateRootSignature()
	{
		// Concept 2: the root signature is the "parameter list" of a draw. This shader reads nothing,
		// so zero slots. A PSO still needs one, and B9 will add root constants for bindless indices.
		D3D12_ROOT_SIGNATURE_DESC desc = {};

		ID3DBlob* pBlob = nullptr;
		ID3DBlob* pErrors = nullptr;
		const HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1_0, &pBlob, &pErrors);
		if (FAILED(hr) && pErrors)
		{
			JN_LOG_ERROR("Root signature: {}", static_cast<const char*>(pErrors->GetBufferPointer()));
		}
		JN_CHECK_HRESULT(hr);

		JN_CHECK_HRESULT(Core::G_pDevice->CreateRootSignature(0, pBlob->GetBufferPointer(), pBlob->GetBufferSize(), IID_PPV_ARGS(&G_pRootSignature)));
		SafeRelease(pBlob);
		SafeRelease(pErrors);
	}

	//-----------------------------------------------------------------------------------------------------------------
	static void CreatePSO()
	{
		// Concept 6: Compile returns validated, SIGNED DXIL. The driver only accepts signed code.
		IDxcBlob* pVS = Shader::Compile("triangle.hlsl", L"VSMain", L"vs_6_6");
		IDxcBlob* pPS = Shader::Compile("triangle.hlsl", L"PSMain", L"ps_6_6");
		JN_CHECK(pVS && pPS, "Triangle shaders failed to compile");

		// Concept 3: the PSO is ONE baked object. Zero-init means every field we don't set is "off":
		// no blending, no depth/stencil, no input layout (we have no vertex buffer until B7).
		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};

		// Concept 2 + 3: bound against the root signature at creation, because the driver bakes
		// resource-access instructions into the machine code.
		desc.pRootSignature = G_pRootSignature;

		// Concept 6: D3D12_SHADER_BYTECODE is only {pointer, size}. It owns nothing; the blob does.
		desc.VS = { pVS->GetBufferPointer(), pVS->GetBufferSize() };
		desc.PS = { pPS->GetBufferPointer(), pPS->GetBufferSize() };

		desc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

		// Concept 5: culling and facing are rasterizer state, so they live in the PSO.
		// Clockwise = front (FrontCounterClockwise FALSE), back faces are culled before shading.
		desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;   // WIREFRAME here would be a second PSO
		desc.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
		desc.RasterizerState.FrontCounterClockwise = FALSE;
		desc.RasterizerState.DepthClipEnable = TRUE;

		desc.SampleMask = UINT_MAX;
		desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;  // only the TYPE is baked; the exact topology is set on the command list
		desc.NumRenderTargets = 1;
		desc.RTVFormats[0] = Swapchain::G_eFormat;                    // output format change = new PSO, must match the swapchain
		desc.SampleDesc.Count = 1;

		JN_CHECK_HRESULT(Core::G_pDevice->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&G_pPSO)));

		// Concept 6: the driver read the bytes during the call and made its own copy. Only now is release safe.
		SafeRelease(pVS);
		SafeRelease(pPS);
	}

	//-----------------------------------------------------------------------------------------------------------------
	void Init()
	{
		CreateRootSignature();  // first: the PSO is baked against it
		CreatePSO();
	}

	//-----------------------------------------------------------------------------------------------------------------
	void Shutdown()
	{
		SafeRelease(G_pPSO);
		SafeRelease(G_pRootSignature);
	}

	ID3D12RootSignature* GetRootSignature() { return G_pRootSignature; }
	ID3D12PipelineState* GetPSO() { return G_pPSO; }
}
	