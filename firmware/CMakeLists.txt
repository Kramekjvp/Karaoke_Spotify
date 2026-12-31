# Ferramentas de PC (testes e simulador). O firmware usa o platformio.ini.
#   cmake -B build -DLOVYANGFX=/caminho/para/LovyanGFX && cmake --build build
cmake_minimum_required(VERSION 3.13)
project(letras_pc C CXX)
set(CMAKE_CXX_STANDARD 17)

enable_testing()
add_executable(teste_texto testes/teste_texto.cpp src/texto.cpp)
add_test(NAME texto COMMAND teste_texto)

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
