add_executable(careueyes_tests
    test_main.cpp
    test_color_temp.cpp
    test_gamma_ramp.cpp
    test_sunrise_sunset.cpp
    test_version.cpp
    test_autostart.cpp
)

target_include_directories(careueyes_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(careueyes_tests PRIVATE careueyes_core)

include(CTest)
add_test(NAME careueyes_unit_tests COMMAND careueyes_tests)
