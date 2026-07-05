
add_executable(Pretty main.cpp MainWindow.cpp)

target_precompile_headers(Pretty PRIVATE precomp.h)

target_link_libraries(Pretty PRIVATE fltk fltk_images)
