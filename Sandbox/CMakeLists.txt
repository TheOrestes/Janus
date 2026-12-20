# Test application that exercises the engine. It owns main().
add_executable(Sandbox src/main.cpp)

# Same Solution Explorer folder-tree pattern as the Janus target.
get_target_property(SANDBOX_SOURCES Sandbox SOURCES)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src FILES ${SANDBOX_SOURCES})

# PRIVATE: Sandbox is an end product, nothing links against it.
target_link_libraries(Sandbox PRIVATE Janus)

# Copy Assets/ next to the exe after each build, so GetAssetPath() finds them
# no matter where the exe is launched from.
add_custom_target(CopyAssets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/Assets
            $<TARGET_FILE_DIR:Sandbox>/Assets)
add_dependencies(Sandbox CopyAssets)

# Agility SDK runtime goes in D3D12/ beside the exe, where D3D12SDKPath will
# point. The debug layer DLL must come from the same package or the debug
# layer fails to load.
# copy_if_different does not create the destination folder, so make it first.
add_custom_command(TARGET Sandbox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:Sandbox>/D3D12
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${agility_SOURCE_DIR}/build/native/bin/x64/D3D12Core.dll
            ${agility_SOURCE_DIR}/build/native/bin/x64/d3d12SDKLayers.dll
            $<TARGET_FILE_DIR:Sandbox>/D3D12)

# DXC runtime. dxil.dll is the validator/signer and must sit next to
# dxcompiler.dll, or signing fails in confusing ways.
add_custom_command(TARGET Sandbox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${dxc_SOURCE_DIR}/build/native/bin/x64/dxcompiler.dll
            ${dxc_SOURCE_DIR}/build/native/bin/x64/dxil.dll
            $<TARGET_FILE_DIR:Sandbox>)

# F5 in Visual Studio runs Sandbox (not ALL_BUILD) from the exe's folder.
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Sandbox)
set_target_properties(Sandbox PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:Sandbox>)
