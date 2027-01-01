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

add_subdirectory(core)
add_subdirectory(cli)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

# add_subdirectory(gui)
install(FILES README.md DESTINATION share/doc/retroforge)
install(PROGRAMS integracao/instalar-menu.sh integracao/retroforge-menu
        DESTINATION share/retroforge/integracao)

set(CPACK_GENERATOR TGZ)
set(CPACK_PACKAGE_NAME retroforge)
set(CPACK_PACKAGE_FILE_NAME retroforge-${PROJECT_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR})
include(CPack)
