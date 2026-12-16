# Software-in-the-loop: the same core as on the target, with a simulated HAL.
add_executable(sil main.c scenario.c hal_sil.c)
target_link_libraries(sil PRIVATE core)

# Every scenario is also an automated test.
foreach(scenario overheat sensor_open sensor_glitch)
    add_test(NAME sil_${scenario}
             COMMAND sil ${CMAKE_CURRENT_SOURCE_DIR}/scenarios/${scenario}.txt)
endforeach()
