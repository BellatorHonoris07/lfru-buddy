cmake_minimum_required(VERSION 3.15)
project(lfru-buddy)

find_package(Boost REQUIRED)

if(USE_CLANG_TIDY)
    find_program(CLANG_TIDY_EXE NAMES "clang-tidy")
    if(CLANG_TIDY_EXE)
        set(CMAKE_CXX_CLANG_TIDY
                ${CLANG_TIDY_EXE}
                --extra-arg=-I${BOOST_ROOT}/include
        )
    endif()
endif()

add_library(${PROJECT_NAME}
        include/acp/Allocator.hpp src/Allocator.cpp
        include/acp/Pool.hpp      src/Pool.cpp
        include/acp/Cache.hpp
)

target_include_directories(${PROJECT_NAME} PUBLIC
        include
        ${Boost_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME} PUBLIC
        Boost::boost
)

add_library(acp::acp ALIAS ${PROJECT_NAME})

enable_testing()
find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(runUnitTests tests/test_alloc.cpp tests/test_cache.cpp)

target_include_directories(runUnitTests PRIVATE
        include
)

target_link_libraries(runUnitTests PRIVATE
        GTest::GTest
        acp::acp
        Boost::boost
)

gtest_discover_tests(runUnitTests)

if(COMPILE_OPTS)
    target_compile_options(${PROJECT_NAME} PUBLIC ${COMPILE_OPTS})
    target_link_options(${PROJECT_NAME} PUBLIC ${LINK_OPTS})
    target_compile_options(runUnitTests PUBLIC ${COMPILE_OPTS})
    target_link_options(runUnitTests PUBLIC ${LINK_OPTS})
endif()