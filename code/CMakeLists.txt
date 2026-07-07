add_executable(StickmanBadminton WIN32
    main.cpp
    app/GameApp.cpp
    model/GameModel.cpp
    viewmodel/GameViewModel.cpp
    view/GameWindow.cpp
)

target_include_directories(StickmanBadminton PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(StickmanBadminton PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(StickmanBadminton PRIVATE
    user32
    gdi32
)

add_executable(StickmanBadmintonSmokeTest
    tests/ModelSmokeTest.cpp
    model/GameModel.cpp
)

target_include_directories(StickmanBadmintonSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_test(NAME StickmanBadmintonSmokeTest COMMAND StickmanBadmintonSmokeTest)
