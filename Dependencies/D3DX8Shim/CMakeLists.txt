# [local-build patch] Minimal D3DX8 implementation for 64-bit builds.
# The bundled d3dx8.lib is 32-bit only; this static library provides the
# subset of D3DX8 the game links against. Include directories are supplied
# from cmake/dx8.cmake (the min-dx8-sdk source dir).
add_library(d3dx8shim STATIC d3dx8shim.cpp)

target_compile_definitions(d3dx8shim PRIVATE WIN32_LEAN_AND_MEAN)
