cmake_minimum_required(VERSION 3.20)
project(d3d9ex_wrapper LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(DX9toEx SHARED
        src/dllmain.cpp
        src/proxy.h
        src/logger.cpp
        src/D3D9/WrappedD3D9.cpp
        src/D3D9/WrappedDevice9.cpp
        src/D3D9/WrappedTexture9.cpp
        src/D3D9/WrappedSurface9.cpp
        src/D3D9/WrappedCubeTexture9.cpp
        src/D3D9/WrappedVolume9.cpp
        src/D3D9/WrappedVolumeTexture9.cpp
        src/D3D9/WrappedVertexBuffer9.cpp
        src/D3D9/WrappedIndexBuffer9.cpp
)

target_include_directories(DX9toEx PRIVATE
        src
        ${CMAKE_SOURCE_DIR}
)

target_include_directories(DX9toEx PRIVATE
        src/D3D9
        ${CMAKE_SOURCE_DIR}
)

set_target_properties(DX9toEx PROPERTIES
        OUTPUT_NAME "d3d9"
        PREFIX ""
)

target_sources(DX9toEx PRIVATE src/proxy.def)

target_link_libraries(DX9toEx PRIVATE
        kernel32
        user32
        dxguid
)

target_compile_definitions(DX9toEx PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
)