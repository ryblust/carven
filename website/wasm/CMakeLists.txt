cmake_minimum_required(VERSION 3.21)
project(carven_playground LANGUAGES CXX)

if(NOT WASI OR NOT EXISTS "${Carven_EXECUTABLE}")
    message(FATAL_ERROR "Use the WASI SDK preview 1 toolchain and set Carven_EXECUTABLE")
endif()
get_filename_component(root "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
include("${root}/cmake/Carven.cmake")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
_carven_compile("${root}" "${generated}" --no-entry
    "${CMAKE_CURRENT_SOURCE_DIR}/entry.cv;${root}/tools/hosting/src/entry.cv")
_carven_array(sources product native_sources)
_carven_array(includes product include_dirs)
string(JSON sdk GET "${product}" craft_roots 0)
string(JSON runtime GET "${product}" pch header)

# The reactor supplies its own I/O and host catalog. Keep the selected
# generated units and provide the native implementations for WASI below.
set(modules)
foreach(source IN LISTS sources)
    cmake_path(IS_PREFIX generated "${source}" NORMALIZE generated_source)
    if(generated_source)
        list(APPEND modules "${source}")
    endif()
endforeach()

add_library(translated OBJECT ${modules})
target_precompile_headers(translated PRIVATE "${generated}/${runtime}")
# Match the Hosting source directory used by the native distribution.
file(GLOB hosting CONFIGURE_DEPENDS "${root}/tools/hosting/src/*.cpp")
add_executable(carven
    ${hosting}
    "${CMAKE_CURRENT_SOURCE_DIR}/bridge.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/catalog.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/native-io.cpp"
    "${root}/src/evaluation/native/execution.cpp"
    "${sdk}/runtime/text/utf8_native.cpp"
    "${sdk}/std/fs/native.cpp"
    "${sdk}/std/channel/native.cpp"
)
target_link_libraries(carven PRIVATE translated)
foreach(target IN ITEMS translated carven)
    target_include_directories(${target} PRIVATE "${root}/tools/hosting/include" ${includes})
    target_compile_features(${target} PRIVATE cxx_std_23)
    target_compile_definitions(${target} PRIVATE NDEBUG)
    target_compile_options(${target} PRIVATE -O1 -fno-exceptions -fno-rtti
        -ffunction-sections -fdata-sections
        "-ffile-prefix-map=${root}=." "-ffile-prefix-map=${sdk}=crafts/carven"
        "-ffile-prefix-map=${CMAKE_CURRENT_BINARY_DIR}=.")
endforeach()
target_link_options(carven PRIVATE -mexec-model=reactor
    -Wl,--export=carven_execute -Wl,--export=carven_close
    -Wl,-z,stack-size=2097152 -Wl,--gc-sections -Wl,--strip-all)

# Package the reactor with the exact SDK that supplied its declarations.
get_filename_component(wasi "${CMAKE_CXX_COMPILER}/../.." ABSOLUTE)
find_program(node NAMES node REQUIRED)
file(GLOB_RECURSE crafts CONFIGURE_DEPENDS "${sdk}/*.cv")
set(assets "${root}/website/public/playground-assets")
set(notices "${root}/website/src/playground/third-party-notices.txt")
set(package "${CMAKE_CURRENT_SOURCE_DIR}/package.mjs")
add_custom_command(
    OUTPUT "${assets}/compiler-revision.txt" "${assets}/carven.wasm" "${assets}/crafts.json"
           "${assets}/LICENSE.txt" "${assets}/THIRD-PARTY-NOTICES.txt"
    COMMAND "${node}" "${package}" "$<TARGET_FILE:carven>" "${sdk}" "${wasi}" "${assets}"
    DEPENDS carven ${crafts} "${root}/LICENSE" "${notices}" "${wasi}/VERSION" "${package}"
    VERBATIM
)
add_custom_target(playground ALL DEPENDS "${assets}/compiler-revision.txt")
