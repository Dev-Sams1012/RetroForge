foreach(nome conversao identificacao biblioteca metadados estimativa)
    add_executable(teste_${nome} teste_${nome}.cpp)
    target_link_libraries(teste_${nome} PRIVATE retroforge_core retroforge_avisos)
    add_test(NAME ${nome} COMMAND teste_${nome})
endforeach()

find_package(OpenSSL REQUIRED)
# Para conferir os hashes contra as bibliotecas usadas.
target_link_libraries(teste_estimativa PRIVATE retroforge_xxhash OpenSSL::Crypto)

add_test(NAME cli COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/teste_cli.sh $<TARGET_FILE:retroforge_cli>)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME metadados_cli
             COMMAND Python3::Interpreter -I ${CMAKE_CURRENT_SOURCE_DIR}/teste_metadados_cli.py
                     $<TARGET_FILE:retroforge_cli>)
    add_test(NAME interativo
             COMMAND Python3::Interpreter -I ${CMAKE_CURRENT_SOURCE_DIR}/teste_interativo.py
                     $<TARGET_FILE:retroforge_cli>)
endif()
