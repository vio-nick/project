add_library(
    survival_model
    common/GameSnapshot.h
    common/Types.h
    model/GameConfig.h
    model/GameModel.h
    model/GameModel.cpp
)

target_include_directories(survival_model PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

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
