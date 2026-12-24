set(SRC
    ctf_referee.cpp
    ctf_referee.hpp
)

set(LIBS
    argos3core_${ARGOS_BUILD_FOR}
    argos3plugin_${ARGOS_BUILD_FOR}_pipuck
    argos3plugin_${ARGOS_BUILD_FOR}_entities
)

# The drawing needs the ARGoS Qt-OpenGL visualization.
# Without it the referee still builds, nothing is drawn.
if(ARGOS_QTOPENGL_FOUND)
  include_directories(${ARGOS_QTOPENGL_INCLUDE_DIRS})
  list(APPEND SRC qt_user_functions.cpp qt_user_functions.hpp)
  list(APPEND LIBS argos3plugin_${ARGOS_BUILD_FOR}_qtopengl ${ARGOS_QTOPENGL_LIBRARIES})
endif()

add_library(ctf_referee MODULE ${SRC})
target_link_libraries(ctf_referee PUBLIC ${LIBS})
target_include_directories(ctf_referee PUBLIC ${ARGOS_INCLUDE_DIRS})
