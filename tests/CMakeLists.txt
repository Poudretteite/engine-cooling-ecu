add_library(hal_fake STATIC fakes/hal_fake.c)
target_include_directories(hal_fake PUBLIC fakes ${PROJECT_SOURCE_DIR}/hal)
target_link_libraries(hal_fake PRIVATE unity)

# Each module has its own test program: test_<module>.c
foreach(module temperature sensor_diag fan cooling_state cooling can_comm console)
    add_executable(test_${module} test_${module}.c)
    target_link_libraries(test_${module} PRIVATE core hal_fake unity)
    add_test(NAME ${module} COMMAND test_${module})
endforeach()
