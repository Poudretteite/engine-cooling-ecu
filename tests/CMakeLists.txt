add_library(hal_fake STATIC fakes/hal_fake.c)
target_include_directories(hal_fake PUBLIC fakes ${PROJECT_SOURCE_DIR}/hal)

add_executable(test_smoke test_smoke.c)
target_link_libraries(test_smoke PRIVATE core hal_fake)
add_test(NAME smoke COMMAND test_smoke)
