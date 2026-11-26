cmake_minimum_required(VERSION 3.22)

option(ASTER_WEB "Build the standalone WebAssembly release" OFF)
if(ASTER_WEB)
    project(AsterRelay LANGUAGES NONE)
else()
    project(AsterRelay LANGUAGES C)
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
endif()

find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
if(NOT ANDROID)
    include(CTest)
endif()

set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(rules_h "${generated}/relay_rules.h")
set(rules_c "${generated}/relay_program.c")
add_custom_command(
    OUTPUT "${rules_h}" "${rules_c}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${generated}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/logic/relay.asm" "${rules_h}" "${rules_c}"
    DEPENDS tools/assemble.py logic/relay.asm
    VERBATIM
)
set(core_sources core/vm.c core/game.c core/ui.c)

if(ASTER_WEB)
    find_program(ASTER_CLANG NAMES clang clang-21 clang-20 clang-19 clang-18 clang-17 REQUIRED)
    set(wasm "${CMAKE_CURRENT_BINARY_DIR}/aster.wasm")
    set(web "${CMAKE_CURRENT_BINARY_DIR}/web")
    add_custom_command(
        OUTPUT "${wasm}"
        COMMAND "${ASTER_CLANG}" --target=wasm32 -std=c11 -O2 -Wall -Wextra -Wpedantic
                -ffreestanding -fno-builtin -nostdlib -fuse-ld=lld
                -Wl,--no-entry -Wl,--export-memory -Wl,--strip-all
                "-I${CMAKE_CURRENT_SOURCE_DIR}/core" "-I${generated}"
                ${core_sources} "${rules_c}" platforms/web/wasm.c -o "${wasm}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        DEPENDS ${core_sources} core/vm.h core/game.h core/ui.h "${rules_h}" "${rules_c}"
                platforms/web/wasm.c
        VERBATIM
    )
    add_custom_command(
        OUTPUT "${web}/index.html" "${web}/app.js" "${web}/style.css" "${web}/engine.js"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${web}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/platforms/web/index.html"
                "${CMAKE_CURRENT_SOURCE_DIR}/platforms/web/app.js"
                "${CMAKE_CURRENT_SOURCE_DIR}/platforms/web/style.css" "${web}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_wasm.py"
                "${wasm}" "${web}/engine.js"
        DEPENDS "${wasm}" tools/embed_wasm.py
                platforms/web/index.html platforms/web/app.js platforms/web/style.css
        VERBATIM
    )
    add_custom_target(aster_web ALL DEPENDS "${web}/index.html" "${web}/app.js"
                                            "${web}/style.css" "${web}/engine.js")
    if(BUILD_TESTING)
        find_program(NODE_JS node REQUIRED)
        add_test(NAME web_integration COMMAND "${NODE_JS}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/web.mjs" "${wasm}" "${web}/engine.js")
    endif()
    return()
endif()

add_library(aster_core STATIC ${core_sources} "${rules_c}" "${rules_h}")
target_include_directories(aster_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/core" "${generated}")
set_target_properties(aster_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(aster_core PRIVATE /W4)
else()
    target_compile_options(aster_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(ANDROID)
    add_library(aster_android SHARED platforms/android/jni.c)
    target_link_libraries(aster_android PRIVATE aster_core)
elseif(WIN32)
    add_executable(AsterRelay WIN32 platforms/windows/main.c)
    target_link_libraries(AsterRelay PRIVATE aster_core user32 gdi32)
    if(MINGW)
        target_link_options(AsterRelay PRIVATE -Wl,--subsystem,windows)
    endif()
    add_executable(AsterRelayTerminal platforms/windows/terminal.c)
    target_link_libraries(AsterRelayTerminal PRIVATE aster_core)
endif()

if(NOT ANDROID AND BUILD_TESTING)
    foreach(test_name vm game properties)
        add_executable(test_${test_name} tests/test_${test_name}.c)
        target_link_libraries(test_${test_name} PRIVATE aster_core)
        add_test(NAME ${test_name} COMMAND test_${test_name})
    endforeach()
endif()
