cmake_minimum_required(VERSION 3.16)
project(gopc LANGUAGES C)

add_library(gopc STATIC src/shuffle.c)
foreach(game IN ITEMS klondike freecell golf pyramid calculation yukon canfield
    beleaguered_castle four_leaf_clover simple_simon)
  target_sources(gopc PRIVATE src/${game}.c src/${game}_moves.c)
endforeach()
target_include_directories(gopc PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(gopc PUBLIC c_std_11)
set_target_properties(gopc PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)

include(CTest)
if(BUILD_TESTING)
  foreach(test IN ITEMS card shuffle klondike_board klondike_moves klondike_outcome
      freecell_board freecell_moves freecell_outcome golf pyramid calculation yukon
      canfield beleaguered_castle four_leaf_clover simple_simon)
    add_executable(test_${test} tests/test_${test}.c)
    target_link_libraries(test_${test} PRIVATE gopc)
    add_test(NAME ${test} COMMAND test_${test})
  endforeach()
  set_tests_properties(klondike_outcome pyramid canfield golf PROPERTIES TIMEOUT 10)
endif()
