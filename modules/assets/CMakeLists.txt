find_package(simdjson CONFIG QUIET)
if(NOT simdjson_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        simdjson
        GIT_REPOSITORY https://github.com/simdjson/simdjson.git
        GIT_TAG v5.4.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(simdjson)
endif()

add_library(vb_assets STATIC mod.cpp components.cpp)

target_include_directories(vb_assets PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(vb_assets PUBLIC
    vb_base
    simdjson::simdjson
)
