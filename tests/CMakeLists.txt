foreach(nome conversao identificacao biblioteca)
    add_executable(teste_${nome} teste_${nome}.cpp)
    target_link_libraries(teste_${nome} PRIVATE retroforge_core)
    add_test(NAME ${nome} COMMAND teste_${nome})
endforeach()

add_test(NAME cli COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/teste_cli.sh $<TARGET_FILE:retroforge_cli>)
