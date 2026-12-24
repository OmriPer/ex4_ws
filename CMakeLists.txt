cmake_minimum_required(VERSION 3.16)
project(ctf_ws CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

find_package(ARGoS REQUIRED)
include_directories(${ARGOS_INCLUDE_DIR})
link_directories(${ARGOS_LIBRARY_DIR})

add_subdirectory(loop_functions)

# Every folder in teams/ is one team: all its .cpp files make one library, libctf_team_<folder>.
# Each team keeps its symbols to itself (ctf/team_symbols.map), so two teams can use the same
# class names without clashing.
file(GLOB TEAM_DIRS LIST_DIRECTORIES true ${CMAKE_SOURCE_DIR}/teams/*)
foreach(dir ${TEAM_DIRS})
  if(IS_DIRECTORY ${dir})
    get_filename_component(team ${dir} NAME)
    file(GLOB team_src ${dir}/*.cpp)
    if(team_src)
      add_library(ctf_team_${team} MODULE ${team_src})
      target_compile_definitions(ctf_team_${team} PRIVATE CTF_TEAM_LABEL="ctf_team_${team}")
      # ctf_robot.hpp comes first in every file of a team: it forbids ctf_link() and the simulator
      target_compile_options(ctf_team_${team} PRIVATE -include ${CMAKE_SOURCE_DIR}/ctf/ctf_robot.hpp)
      target_link_options(ctf_team_${team} PRIVATE -Wl,--version-script=${CMAKE_SOURCE_DIR}/ctf/team_symbols.map)
      target_include_directories(ctf_team_${team} PRIVATE ${ARGOS_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/ctf ${dir})
      target_link_libraries(ctf_team_${team} PRIVATE
        argos3core_${ARGOS_BUILD_FOR}
        argos3plugin_${ARGOS_BUILD_FOR}_pipuck
        argos3plugin_${ARGOS_BUILD_FOR}_genericrobot
        ${CMAKE_DL_LIBS})
    endif()
  endif()
endforeach()
