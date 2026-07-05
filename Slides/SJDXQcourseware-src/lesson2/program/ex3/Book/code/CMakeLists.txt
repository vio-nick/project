
add_executable(BookHouse main.cpp MainWindow.cpp)

target_precompile_headers(BookHouse PRIVATE precomp.h)

target_link_libraries(BookHouse PRIVATE fltk)
