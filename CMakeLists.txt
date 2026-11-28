cmake_minimum_required(VERSION 3.20)
project(CourseManagementSystem VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# SQLite3
find_package(SQLite3 QUIET)
if(NOT SQLite3_FOUND)
    FetchContent_Declare(
        sqlite3
        URL https://www.sqlite.org/2024/sqlite-amalgamation-3450100.zip
    )
    FetchContent_MakeAvailable(sqlite3)
    add_library(SQLite::SQLite3 STATIC ${sqlite3_SOURCE_DIR}/sqlite3.c)
    target_include_directories(SQLite::SQLite3 PUBLIC ${sqlite3_SOURCE_DIR})
endif()

# sqlite_orm (header-only)
FetchContent_Declare(
    sqlite_orm
    GIT_REPOSITORY https://github.com/fnc12/sqlite_orm.git
    GIT_TAG v1.8.2
)
FetchContent_MakeAvailable(sqlite_orm)

# Статична бібліотека роботи з даними та бізнес-логікою
add_library(course_mgmt_core STATIC
    src/DatabaseManager.cpp
    src/Repository.cpp
    src/BusinessRules.cpp
    src/GradeStrategy.cpp
    src/EnrollmentState.cpp
    src/AnalyticsService.cpp
)

target_include_directories(course_mgmt_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(course_mgmt_core
    PUBLIC
        SQLite::SQLite3
        sqlite_orm::sqlite_orm
)

# Консольний демонстраційний застосунок
add_executable(course_mgmt_demo
    demo/main.cpp
)
target_link_libraries(course_mgmt_demo PRIVATE course_mgmt_core)

# Google Test
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(course_mgmt_tests
    tests/test_course_mgmt.cpp
)
target_link_libraries(course_mgmt_tests PRIVATE course_mgmt_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(course_mgmt_tests)
