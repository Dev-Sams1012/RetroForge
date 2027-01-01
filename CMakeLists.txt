cmake_minimum_required(VERSION 3.20)

project(RetroForge
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RETROFORGE_RUNTIME_ESTATICO "Embutir libstdc++ e libgcc no executavel" OFF)
if(RETROFORGE_RUNTIME_ESTATICO)
    add_link_options(-static-libstdc++ -static-libgcc)
endif()

option(RETROFORGE_WERROR "Tratar warnings como erros" OFF)
set(RETROFORGE_SANITIZE "" CACHE STRING "Sanitizers, ex.: address,undefined ou thread")
if(RETROFORGE_SANITIZE)
    add_compile_options(-fsanitize=${RETROFORGE_SANITIZE} -fno-sanitize-recover=all -g
                        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=${RETROFORGE_SANITIZE})
endif()

# Warnings apenas nos alvos do projeto, nao no codigo de terceiros.
add_library(retroforge_avisos INTERFACE)
target_compile_options(retroforge_avisos INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wnon-virtual-dtor
    -Wold-style-cast)
if(RETROFORGE_WERROR)
    target_compile_options(retroforge_avisos INTERFACE -Werror)
endif()

add_subdirectory(core)
add_subdirectory(cli)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

# add_subdirectory(gui)
install(FILES README.md CHANGELOG.md LICENSE.md COMMERCIAL.md TERCEIROS.md
        DESTINATION share/doc/retroforge)
install(PROGRAMS integracao/install-menu.sh integracao/retroforge-menu
        DESTINATION share/retroforge/integracao)
install(FILES integracao/retroforge.svg
        DESTINATION share/icons/hicolor/scalable/apps)

set(CPACK_GENERATOR TGZ)
set(CPACK_PACKAGE_NAME retroforge)
set(CPACK_PACKAGE_FILE_NAME retroforge-${PROJECT_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR})
include(CPack)
