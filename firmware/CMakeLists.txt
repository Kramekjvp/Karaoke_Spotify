# Ferramentas de PC (testes, busca e simulador). O firmware usa o platformio.ini.
#   cmake -B build -DLOVYANGFX=/caminho/LovyanGFX -DARDUINOJSON=/caminho/ArduinoJson
#   cmake --build build
# As duas opções são independentes; sem elas, só o teste_texto é compilado.
cmake_minimum_required(VERSION 3.13)
project(letras_pc C CXX)
set(CMAKE_CXX_STANDARD 17)

enable_testing()
add_executable(teste_texto testes/teste_texto.cpp src/texto.cpp)
add_test(NAME texto COMMAND teste_texto)

if(ARDUINOJSON)
  add_executable(teste_letra testes/teste_letra.cpp src/letra.cpp src/lrclib.cpp src/estado.cpp)
  add_executable(buscar testes/buscar.cpp src/letra.cpp src/lrclib.cpp)
  foreach(alvo teste_letra buscar)
    target_include_directories(${alvo} PRIVATE ${ARDUINOJSON}/src)
  endforeach()
  add_test(NAME letra COMMAND teste_letra)
endif()

if(LOVYANGFX)
  file(GLOB LGFX
    ${LOVYANGFX}/src/lgfx/Fonts/efont/*.c ${LOVYANGFX}/src/lgfx/Fonts/IPA/*.c
    ${LOVYANGFX}/src/lgfx/utility/*.c ${LOVYANGFX}/src/lgfx/v1/*.cpp
    ${LOVYANGFX}/src/lgfx/v1/panel/*.cpp ${LOVYANGFX}/src/lgfx/v1/touch/*.cpp)
  add_executable(simulador simulador/simulador.cpp src/tela.cpp src/texto.cpp
    src/fontes.cpp ${LGFX})
  target_compile_definitions(simulador PRIVATE LGFX_LINUX_FB)
  target_include_directories(simulador PRIVATE ${LOVYANGFX}/src)
  target_link_libraries(simulador PRIVATE pthread)
endif()
