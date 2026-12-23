
# The engine as a static library (decision 10.6): no DLL boundary, and
# everything is linked straight into the exe that uses it.
# Headers are listed too, only so they show up in Visual Studio's Solution
# Explorer; the compiler finds them through #include regardless.
add_library(Janus STATIC
    src/Core/FileSystem.h
    src/Core/FileSystem.cpp
    src/Core/Log.h
    src/Core/Log.cpp
    src/Core/Window.h
    src/Core/Window.cpp
    src/Core/Input.h
    src/Core/Input.cpp
    src/Core/Math.h
    src/RHI/D3D12/D3D12Common.h
    src/RHI/D3D12/Core.h
    src/RHI/D3D12/Core.cpp
    src/RHI/D3D12/Swapchain.h
    src/RHI/D3D12/Swapchain.cpp
    src/RHI/D3D12/Frame.h
    src/RHI/D3D12/Frame.cpp
    src/RHI/D3D12/Shader.h
    src/RHI/D3D12/Shader.cpp
    src/RHI/D3D12/Pipeline.h
    src/RHI/D3D12/Pipeline.cpp)
target_include_directories(Janus BEFORE PRIVATE ${agility_SOURCE_DIR}/build/native/include)

# DXC headers go AFTER the Agility ones (no BEFORE): both packages carry a
# d3d12shader.h, and the Agility copy must win.
target_include_directories(Janus PRIVATE ${dxc_SOURCE_DIR}/build/native/include)
# dxcompiler.lib is only an import library; the DLL is loaded at run time.
target_link_libraries(Janus PRIVATE ${dxc_SOURCE_DIR}/build/native/lib/x64/dxcompiler.lib)

# Show the files in Solution Explorer as the folder tree on disk (Core/...)
# instead of one flat list. The tree is rooted at src/, so Core/Log.h appears
# under a "Core" folder. Follow this pattern for every new target.
get_target_property(JANUS_SOURCES Janus SOURCES)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src FILES ${JANUS_SOURCES})

# PUBLIC: anything linking Janus can write #include "Core/Log.h".
target_include_directories(Janus PUBLIC src)

# PUBLIC, not PRIVATE: the JN_LOG_* macros expand to spdlog calls inside the
# caller's code, so callers need spdlog's headers and lib as well.
target_link_libraries(Janus PUBLIC spdlog::spdlog)

# PRIVATE: GLFW is used only inside Window.cpp and Input.cpp. No public header
# includes glfw3.h, so Sandbox never sees it. Being a static library, the final
# exe still gets GLFW linked in automatically.
target_link_libraries(Janus PRIVATE glfw)

# PRIVATE: D3D12 and DXGI come from the Windows SDK, so there is nothing to
# fetch. Only the RHI/D3D12 sources use them; Sandbox never sees d3d12.h.
target_link_libraries(Janus PRIVATE d3d12 dxgi)

# Agility SDK headers must win over the Windows SDK's older d3d12.h, so newer
# interfaces (ID3D12Device16 etc.) exist. BEFORE puts them first on the path.
target_include_directories(Janus BEFORE PRIVATE ${agility_SOURCE_DIR}/build/native/include)
