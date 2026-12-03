find_package(simdjson)

add_library(vb_assets STATIC mod.cpp components.cpp)

target_include_directories(vb_assets PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(vb_assets PUBLIC
    vb_base
    simdjson::simdjson
)
