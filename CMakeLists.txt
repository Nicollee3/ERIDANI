cmake_minimum_required(VERSION 3.16)

set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)

project(ElJuegoDeLaVida VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Buscar librerías en MSYS2 UCRT64 si existe
if(EXISTS "C:/msys64/ucrt64")
    list(APPEND CMAKE_PREFIX_PATH "C:/msys64/ucrt64")
endif()

# 1. Intentar usar SFML instalado en el sistema (PC de tu compañera)
find_package(SFML 2.5 COMPONENTS graphics window system QUIET)

# 2. Si no existe en el sistema, descargarlo (Tu PC)
if(NOT SFML_FOUND)
    message(STATUS "SFML no encontrado. Descargando vía FetchContent...")
    
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)

    include(FetchContent)
    FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG        2.6.1
    )
    FetchContent_MakeAvailable(SFML)
endif()

include_directories(include)

file(GLOB_RECURSE FUENTES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)

add_executable(ElJuegoDeLaVida ${FUENTES})

if(MSVC)
    target_compile_options(ElJuegoDeLaVida PRIVATE /utf-8)
endif()

target_link_libraries(ElJuegoDeLaVida PRIVATE sfml-graphics sfml-window sfml-system)

if(EXISTS "${CMAKE_SOURCE_DIR}/tests/prueba_headless.cpp")
    set(FUENTES_PRUEBA ${FUENTES})
    list(REMOVE_ITEM FUENTES_PRUEBA "${CMAKE_SOURCE_DIR}/src/main.cpp")
    add_executable(PruebaHeadless tests/prueba_headless.cpp ${FUENTES_PRUEBA})
    target_compile_definitions(PruebaHeadless PRIVATE SFML_STATIC)
    target_link_libraries(PruebaHeadless PRIVATE sfml-graphics sfml-window sfml-system)
endif()

file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/assets)
add_custom_command(
    TARGET ElJuegoDeLaVida POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:ElJuegoDeLaVida>/assets
    COMMENT "Copiando carpeta assets junto al ejecutable..."
)

if(WIN32)
    get_filename_component(COMPILADOR_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)

    set(TARGETS_CON_RUNTIME ElJuegoDeLaVida)
    if(TARGET PruebaHeadless)
        list(APPEND TARGETS_CON_RUNTIME PruebaHeadless)
    endif()

    foreach(TARGET_NOMBRE ${TARGETS_CON_RUNTIME})
        set(RUNTIMES_PACKED
            "${COMPILADOR_BIN_DIR}/libgcc_s_seh-1.dll"
            "${COMPILADOR_BIN_DIR}/libstdc++-6.dll"
            "${COMPILADOR_BIN_DIR}/libwinpthread-1.dll"
            "C:/msys64/ucrt64/bin/libfreetype-6.dll"
            "C:/msys64/ucrt64/bin/libbrotlicommon.dll"
            "C:/msys64/ucrt64/bin/libbrotlidec.dll"
            "C:/msys64/ucrt64/bin/libbz2-1.dll"
            "C:/msys64/ucrt64/bin/libharfbuzz-0.dll"
            "C:/msys64/ucrt64/bin/libpng16-16.dll"
            "C:/msys64/ucrt64/bin/zlib1.dll"
            "C:/msys64/ucrt64/bin/libgraphite2.dll"
            "C:/msys64/ucrt64/bin/libglib-2.0-0.dll"
            "C:/msys64/ucrt64/bin/libiconv-2.dll"
            "C:/msys64/ucrt64/bin/libintl-8.dll"
        )
        foreach(RUNTIME_ORIGEN ${RUNTIMES_PACKED})
            if(EXISTS "${RUNTIME_ORIGEN}")
                add_custom_command(
                    TARGET ${TARGET_NOMBRE} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${RUNTIME_ORIGEN}"
                            "$<TARGET_FILE_DIR:${TARGET_NOMBRE}>/"
                )
            endif()
        endforeach()
    endforeach()
endif()