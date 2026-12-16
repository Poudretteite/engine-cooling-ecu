add_library(hal_fake STATIC fakes/hal_fake.c)
target_include_directories(hal_fake PUBLIC fakes ${PROJECT_SOURCE_DIR}/hal)

add_executable(test_smoke test_smoke.c)
target_link_libraries(test_smoke PRIVATE core hal_fake)
add_test(NAME smoke COMMAND test_smoke)

# Each module has its own test program: test_<module>.c
foreach(module temperature sensor_diag)
    add_executable(test_${module} test_${module}.c)
    target_link_libraries(test_${module} PRIVATE core unity)
    add_test(NAME ${module} COMMAND test_${module})
endforeach()
