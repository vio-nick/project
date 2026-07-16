add_library(
    survival_model
    common/GameSnapshot.h
    common/Types.h
    model/GameConfig.h
    model/GameModel.h
    model/GameModel.cpp
)

target_include_directories(survival_model PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(survival_model PUBLIC Qt${QT_VERSION_MAJOR}::Core)
target_compile_features(survival_model PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(survival_model PRIVATE /W4 /permissive-)
else()
    target_compile_options(survival_model PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(
    survival_model_tests
    tests/ModelTests.cpp
)

target_link_libraries(survival_model_tests PRIVATE survival_model)

if(MSVC)
    target_compile_options(survival_model_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(survival_model_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME survival_model_tests COMMAND survival_model_tests)

set(viewmodel_sources
        common/GameSnapshot.h
        common/Types.h
        model/GameConfig.h
        model/GameModel.h
        viewmodel/GameSceneViewModel.h
        viewmodel/GameSceneViewModel.cpp
        viewmodel/GameHudViewModel.h
        viewmodel/GameHudViewModel.cpp
        viewmodel/GameSessionViewModel.h
        viewmodel/GameSessionViewModel.cpp
    )

    set(gui_sources
        ${viewmodel_sources}
        view/ViewBindings.h
        view/GameWidget.h
        view/GameWidget.cpp
        view/MainWindow.h
        view/MainWindow.cpp
        app/GameLoop.h
        app/GameLoop.cpp
        app/GameApp.h
        app/GameApp.cpp
        assets/assets.qrc
        main.cpp
    )

    add_library(
        survival_viewmodel
        ${viewmodel_sources}
    )

    target_include_directories(survival_viewmodel PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(survival_viewmodel PUBLIC survival_model Qt${QT_VERSION_MAJOR}::Core)
    target_compile_features(survival_viewmodel PUBLIC cxx_std_20)

    if(MSVC)
        target_compile_options(survival_viewmodel PRIVATE /W4 /permissive-)
    else()
        target_compile_options(survival_viewmodel PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_executable(
        survival_view_demo
        ${gui_sources}
    )

    target_include_directories(survival_view_demo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(
        survival_view_demo
        PRIVATE
            survival_viewmodel
            Qt${QT_VERSION_MAJOR}::Widgets
    )

    if(MSVC)
        target_compile_options(survival_view_demo PRIVATE /W4 /permissive-)
    else()
        target_compile_options(survival_view_demo PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_executable(
        survival_viewmodel_tests
        tests/ViewModelTests.cpp
    )

    target_include_directories(survival_viewmodel_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(
        survival_viewmodel_tests
        PRIVATE
            survival_viewmodel
            Qt${QT_VERSION_MAJOR}::Test
            Qt${QT_VERSION_MAJOR}::Widgets
    )

    if(MSVC)
        target_compile_options(survival_viewmodel_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(survival_viewmodel_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME survival_viewmodel_tests COMMAND survival_viewmodel_tests)

    add_executable(
        survival_input_playthrough_tests
        tests/InputPlaythroughTests.cpp
        view/ViewBindings.h
        view/GameWidget.h
        view/GameWidget.cpp
        view/MainWindow.h
        view/MainWindow.cpp
        assets/assets.qrc
    )

    target_include_directories(survival_input_playthrough_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(
        survival_input_playthrough_tests
        PRIVATE
            survival_viewmodel
            Qt${QT_VERSION_MAJOR}::Test
            Qt${QT_VERSION_MAJOR}::Widgets
    )

    if(MSVC)
        target_compile_options(survival_input_playthrough_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(survival_input_playthrough_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME survival_input_playthrough_tests COMMAND survival_input_playthrough_tests --headless)
    set_tests_properties(survival_input_playthrough_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=minimal")
add_test(NAME survival_view_demo_smoke COMMAND survival_view_demo --smoke)
