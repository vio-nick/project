
add_executable(HelloWorld main.cpp MainWindow.cpp)

target_precompile_headers(HelloWorld PRIVATE precomp.h)

target_link_libraries(HelloWorld PRIVATE fltk)
