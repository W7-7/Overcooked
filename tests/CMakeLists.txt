cmake_minimum_required(VERSION 3.12)

# Can run alone (no Cocos2d-x) or be included by the game.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(OvercookedCoreTests LANGUAGES CXX)
    enable_testing()
endif()

set(CLASSES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Classes")
add_executable(OvercookedTests
    TestMain.cpp TestFramework.h
    "${CLASSES_DIR}/Map/LevelConfig.cpp"
    "${CLASSES_DIR}/Player/InteractionManager.cpp"
    "${CLASSES_DIR}/Kitchen/Food.cpp"
    "${CLASSES_DIR}/Kitchen/Plate.cpp"
    "${CLASSES_DIR}/Kitchen/CuttingStation.cpp"
    "${CLASSES_DIR}/Kitchen/Stove.cpp"
    "${CLASSES_DIR}/Kitchen/Worktop.cpp"
    "${CLASSES_DIR}/Kitchen/PlateRack.cpp"
    "${CLASSES_DIR}/Kitchen/TrashBin.cpp"
    "${CLASSES_DIR}/Kitchen/IngredientSource.cpp"
)
target_include_directories(OvercookedTests PRIVATE "${CLASSES_DIR}")
target_compile_features(OvercookedTests PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(OvercookedTests PRIVATE /utf-8 /EHsc)
endif()

foreach(suite Food Plate Cutting Stove Inventory Worktop Packing Orders LevelConfig Interaction)
    add_test(NAME Overcooked.${suite} COMMAND OvercookedTests ${suite})
endforeach()
