cmake_minimum_required(VERSION 3.18)
project(BurgerRPG LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Python3 REQUIRED COMPONENTS Interpreter Development)

execute_process(
    COMMAND "${Python3_EXECUTABLE}" -m pybind11 --cmakedir
    OUTPUT_VARIABLE pybind11_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE PYBIND11_RESULT
)
if(NOT PYBIND11_RESULT EQUAL 0)
    message(FATAL_ERROR "pybind11 not found for ${Python3_EXECUTABLE}. Run: pip install pybind11")
endif()

find_package(pybind11 CONFIG REQUIRED PATHS "${pybind11_DIR}")

set(CORE_SOURCES
    backend/src/Ability.cpp
    backend/src/AbilityDatabase.cpp
    backend/src/AIStrategy.cpp
    backend/src/AttackAbility.cpp
    backend/src/Battle.cpp
    backend/src/BleedEffect.cpp
    backend/src/BossAI.cpp
    backend/src/BurnEffect.cpp
    backend/src/Campaign.cpp
    backend/src/Character.cpp
    backend/src/CleanseHealAbility.cpp
    backend/src/Effect.cpp
    backend/src/EffectFactory.cpp
    backend/src/Encounter.cpp
    backend/src/HealthAbility.cpp
    backend/src/Ingredient.cpp
    backend/src/PoisonEffect.cpp
    backend/src/RegenEffect.cpp
    backend/src/SaveManager.cpp
    backend/src/SimpleAI.cpp
    backend/src/StunEffect.cpp
    backend/src/VampireAbility.cpp
    backend/src/WordBank.cpp
)

# 1. Python C++ extension module (rpg_core.pyd) -> outputs directly into frontend/
pybind11_add_module(rpg_core ${CORE_SOURCES} backend/src/bindings.cpp)
target_include_directories(rpg_core PRIVATE backend/include)
set_target_properties(rpg_core PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/frontend"
    LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/frontend"
    LIBRARY_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/frontend"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/frontend"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/frontend"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/frontend"
)

# 2. Optional console test executable
add_executable(rpg_console ${CORE_SOURCES} backend/src/main.cpp)
target_include_directories(rpg_console PRIVATE backend/include)
