#include "Core/FileSystem.h"
#include "Core/Input.h"
#include "Core/Log.h"
#include "Core/Window.h"
#include "RHI/D3D12/Core.h"
#include "RHI/D3D12/Swapchain.h"
#include "RHI/D3D12/Frame.h"
#include "RHI/D3D12/Shader.h"

// Agility SDK loader hooks: the D3D12 loader looks for these two exports in
// the exe. Version must match the NuGet package (1.620.1 -> 620).
extern "C"
{
    __declspec(dllexport) extern const UINT D3D12SDKVersion = 620;
    __declspec(dllexport) extern const char* D3D12SDKPath = ".\\D3D12\\";
}

int main()
{
    JN::LogInit();

    JN::Window window(1280, 720, "Janus");
    APP_LOG_INFO("Window created");

    JN::D3D12::Core::Init();
    JN::D3D12::Swapchain::Create(window.GetNativeHandle(), 1280, 720);
    JN::D3D12::Frame::Init();
    JN::D3D12::Shader::Init();

    IDxcBlob* pVS = JN::D3D12::Shader::Compile("triangle.hlsl", L"VSMain", L"vs_6_6");
    IDxcBlob* pPS = JN::D3D12::Shader::Compile("triangle.hlsl", L"PSMain", L"ps_6_6");
    if (pVS && pPS)
    {
        APP_LOG_INFO("Shaders compiled: VS {} bytes, PS {} bytes", pVS->GetBufferSize(), pPS->GetBufferSize());
    }

    JN::D3D12::SafeRelease(pVS);
    JN::D3D12::SafeRelease(pPS);

    APP_LOG_INFO("Exe dir: {}", JN::GetExecutableDirectory().string());

    std::vector<char> data;
    if (JN::ReadAssetFile("test.txt", data))
    {
        APP_LOG_INFO("test.txt: {} bytes", data.size());
    }

    while (!window.ShouldClose())
    {
        window.PollEvents();

        int iWidth = 0;
        int iHeight = 0;
        window.GetFramebufferSize(iWidth, iHeight);

        if (iWidth == 0 || iHeight == 0)    // minimized, nothing to draw, sleep until the windows comes back
        {
            window.WaitEvents();
            continue;
        }

        JN::D3D12::Swapchain::Resize(static_cast<UINT>(iWidth), static_cast<UINT>(iHeight));
        JN::D3D12::Frame::RenderFrame();

        if (JN::IsActionDown(window, JN::InputAction::Quit))
        {
            break;
        }

        if (JN::IsActionDown(window, JN::InputAction::MoveForward))
        {
            APP_LOG_DEBUG("MoveForward");
        }
    }

    JN::D3D12::Core::WaitIdle();
    JN::D3D12::Frame::Shutdown();
    JN::D3D12::Shader::Shutdown();
    JN::D3D12::Swapchain::Destroy();
    JN::D3D12::Core::Shutdown();

    return 0;
}
