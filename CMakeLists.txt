cmake_minimum_required(VERSION 3.10)
project(breakout_week2)

find_package(raylib REQUIRED)

add_executable(breakout_week2
    main.cpp
    src/Game.cpp
    src/Ball.cpp
    src/Paddle.cpp
    src/Brick.cpp
    src/AsyncLoader.cpp
    src/Particle.cpp
    src/PerformanceTest.cpp
    src/PowerUp.cpp
    src/PowerUpEffects.cpp
)

target_include_directories(breakout_week2 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(breakout_week2 raylib)
