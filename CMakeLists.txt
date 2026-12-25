cmake_minimum_required(VERSION 3.24)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/mod.json" MANIFEST)
string(JSON MOD_VERSION GET "${MANIFEST}" version)
project(MT2GameMaster VERSION ${MOD_VERSION} LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(MT2FW_SOURCE "" CACHE PATH "MT2 Mod Framework source")
if(NOT EXISTS "${MT2FW_SOURCE}/include/mt2fw/plugin.h")
    message(FATAL_ERROR "Set MT2FW_SOURCE to the MT2 Mod Framework source")
endif()
add_library(MT2GameMaster SHARED src/plugin.cpp)
target_include_directories(MT2GameMaster PRIVATE "${MT2FW_SOURCE}/include" "${MT2FW_SOURCE}/third_party/vendor")
target_compile_definitions(MT2GameMaster PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX GAMEMASTER_VERSION="${MOD_VERSION}")
# 4324: links to characters keep the alignment that they have in the game.
target_compile_options(MT2GameMaster PRIVATE /W4 /WX /wd4324 /utf-8)
target_link_libraries(MT2GameMaster PRIVATE bcrypt)
set_target_properties(MT2GameMaster PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/package/doodesch.gamemaster>")
file(GLOB PICTURES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/*.png")
add_custom_command(TARGET MT2GameMaster POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/mod.json" "$<TARGET_FILE_DIR:MT2GameMaster>/mod.json"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:MT2GameMaster>/data"
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:MT2GameMaster>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PICTURES} "$<TARGET_FILE_DIR:MT2GameMaster>/assets")

enable_testing()
add_executable(order_tests tests/order_tests.cpp)
target_compile_options(order_tests PRIVATE /W4 /WX /utf-8)
add_test(NAME orders COMMAND order_tests)
