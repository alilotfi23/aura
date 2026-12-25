add_executable(aura_tests
    test_main.cpp
    test_color_temp.cpp
    test_gamma_ramp.cpp
    test_sunrise_sunset.cpp
    test_version.cpp
    test_presets.cpp
    test_autostart.cpp
)

target_include_directories(aura_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(aura_tests PRIVATE aura_core)

include(CTest)
add_test(NAME aura_unit_tests COMMAND aura_tests)
