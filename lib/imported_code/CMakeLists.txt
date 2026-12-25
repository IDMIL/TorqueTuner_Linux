# include_directories("./include")
file(GLOB SOURCES src/*.cpp)

add_library(Imported_Code SHARED ${SOURCES})
target_include_directories(Imported_Code PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)





