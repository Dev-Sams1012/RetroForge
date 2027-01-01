file(GLOB_RECURSE CLI_SOURCES 
    CONFIGURE_DEPENDS 
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_executable(retroforge_cli
    ${CLI_SOURCES}
)

set_target_properties(retroforge_cli PROPERTIES OUTPUT_NAME retroforge)

target_link_libraries(retroforge_cli PRIVATE 
    retroforge_core
    retroforge_avisos
)

target_include_directories(retroforge_cli SYSTEM PRIVATE 
    ${CMAKE_SOURCE_DIR}/external/CLI11/include
)

include(GNUInstallDirs)
install(TARGETS retroforge_cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
