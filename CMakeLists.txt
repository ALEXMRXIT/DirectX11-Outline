cmake_minimum_required(VERSION 3.15)
project(DirectXCube VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

if(WIN32)
    add_compile_definitions(
        WIN32
        _WINDOWS
        UNICODE
        _UNICODE
    )
endif()

add_executable(${PROJECT_NAME} main.cpp)

target_link_libraries(${PROJECT_NAME}
    d3d11.lib
    d3dcompiler.lib
    dxgi.lib
    dxguid.lib
    winmm.lib
    user32.lib
    gdi32.lib
    shell32.lib
)

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()