file(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.cpp)
idf_component_register(SRCS ${app_sources} INCLUDE_DIRS ../include ../../shared
                       EMBED_TXTFILES ../web/index.html)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++17)
