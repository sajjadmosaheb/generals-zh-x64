FetchContent_Declare(
    dx8
    GIT_REPOSITORY https://github.com/TheSuperHackers/min-dx8-sdk.git
    GIT_TAG        7bddff8c01f5fb931c3cb73d4aa8e66d303d97bc
)

FetchContent_MakeAvailable(dx8)

# [local-build patch] 64-bit builds: the bundled d3dx8.lib (and the Windows
# SDK's) are 32-bit only. Link a minimal local D3DX8 implementation and use
# the Windows SDK's 64-bit dinput8/dxguid for DirectInput.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../Dependencies/D3DX8Shim D3DX8Shim)
    target_include_directories(d3dx8shim PRIVATE ${dx8_SOURCE_DIR})
    target_link_libraries(d3d8lib INTERFACE d3dx8shim dinput8 dxguid)
endif()
