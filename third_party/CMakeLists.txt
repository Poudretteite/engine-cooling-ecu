# Unity 2.6.1, MIT licence, https://github.com/ThrowTheSwitch/Unity (unmodified)
add_library(unity STATIC unity/unity.c)
target_include_directories(unity SYSTEM PUBLIC unity)
