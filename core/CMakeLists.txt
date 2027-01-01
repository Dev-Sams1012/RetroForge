if(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBZIP REQUIRED IMPORTED_TARGET libzip)

    if(TARGET PkgConfig::LIBZIP AND NOT TARGET libzip::zip)
        add_library(libzip::zip ALIAS PkgConfig::LIBZIP)
    endif()
else()
    find_package(libzip CONFIG REQUIRED)
endif()

file(GLOB_RECURSE CORE_SOURCES 
    CONFIGURE_DEPENDS 
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(retroforge_core STATIC
    ${CORE_SOURCES}
)

target_include_directories(retroforge_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(retroforge_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/retroforge/core/BuildInfo.hpp.in
    ${CMAKE_BINARY_DIR}/generated/BuildInfo.hpp
    @ONLY
)

target_include_directories(retroforge_core PUBLIC
    ${CMAKE_BINARY_DIR}/generated
)

target_compile_features(retroforge_core PUBLIC cxx_std_20)

find_package(Threads REQUIRED)
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json 3.2 REQUIRED)

# xxHash e' compilado junto, a partir apenas do xxhash.c.
include(FetchContent)
FetchContent_Declare(
    xxhash
    URL https://github.com/Cyan4973/xxHash/archive/refs/tags/v0.8.2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_GetProperties(xxhash)
if(NOT xxhash_POPULATED)
    FetchContent_Populate(xxhash)
endif()
enable_language(C)
add_library(retroforge_xxhash STATIC ${xxhash_SOURCE_DIR}/xxhash.c)
target_include_directories(retroforge_xxhash SYSTEM PUBLIC ${xxhash_SOURCE_DIR})

target_link_libraries(retroforge_core PRIVATE
    libzip::zip
    Threads::Threads
    CURL::libcurl
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
    retroforge_xxhash
)
target_link_libraries(retroforge_core PRIVATE $<BUILD_INTERFACE:retroforge_avisos>)