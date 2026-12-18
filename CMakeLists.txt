cmake_minimum_required(VERSION 3.20)
project(NosTaleClientStudio CXX)

# Output: EWSF.EWS (32-bit DLL that the NosTale client loads as its splash screen).
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Buduj w trybie 32-bit: cmake -A Win32")
endif()

set(SRC
    src/loader/main.cpp
    src/loader/Diag.cpp
    src/loader/GameMemory.cpp
    src/demo/Demo.cpp
    src/windows/WindowLoader.cpp
    src/features/Tracker.cpp
    src/features/Collection.cpp
    src/features/Extras.cpp
    src/features/Lang.cpp
    src/features/Looks.cpp
    src/features/Workshop.cpp
    src/features/Discord.cpp
    src/game/GameApi.cpp
    src/core/MemoryHelper/TrampolineHook.cpp
    src/core/Api/Managers/PacketManager/PacketManager.cpp
    src/core/Api/Managers/MapManager/ColorManager/ColorManager.cpp
    src/core/Api/Managers/ConnectionManager/ServChanManager/ServChanManager.cpp
    third_party/widgetkit/WidgetKit.cpp
    third_party/widgetkit/Slider.cpp
    third_party/widgetkit/Dropdown.cpp
)
add_library(EWSF SHARED ${SRC})
target_include_directories(EWSF PRIVATE
    third_party
    third_party/stub
    third_party/widgetkit
    third_party/nossdk/classes
    third_party/nossdk/classes/enums
    third_party/nossdk/classes/structs
)
target_compile_definitions(EWSF PRIVATE WIN32 NDEBUG _WINDOWS _USRDLL UNICODE _UNICODE NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(EWSF PRIVATE /std:c++latest /permissive- /utf-8 /EHsc /O2 /MP
    /FI${CMAKE_SOURCE_DIR}/src/core/RGForceInclude.h)
set_property(TARGET EWSF PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
target_link_libraries(EWSF PRIVATE kernel32 user32 gdi32 advapi32 shell32 ole32 oleaut32 psapi gdiplus)
set_target_properties(EWSF PROPERTIES SUFFIX ".EWS")
