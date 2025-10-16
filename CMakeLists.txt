cmake_minimum_required(VERSION 3.16)
project(SAT_Solver)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/parser)
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/formula)
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/solver)
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/tests)
file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/tests/sample_cnf)

add_executable(sat_solver
    main.cpp
    parser/Parser.cpp
    parser/InputHandler.cpp
    formula/Formula.cpp
    solver/NaiveSolver.cpp
    solver/GRASPSolver.cpp
    solver/SolverRunner.cpp
)

add_executable(test_solver
    tests/test_cases.cpp
    parser/Parser.cpp
    parser/InputHandler.cpp
    formula/Formula.cpp
    solver/NaiveSolver.cpp
    solver/GRASPSolver.cpp
    solver/SolverRunner.cpp
)
file(COPY tests/sample_cnf/ DESTINATION ${CMAKE_BINARY_DIR}/tests/sample_cnf/)

target_include_directories(sat_solver PRIVATE
    ${CMAKE_SOURCE_DIR}/parser
    ${CMAKE_SOURCE_DIR}/formula
    ${CMAKE_SOURCE_DIR}/solver
)

target_include_directories(test_solver PRIVATE
    ${CMAKE_SOURCE_DIR}/parser
    ${CMAKE_SOURCE_DIR}/formula
    ${CMAKE_SOURCE_DIR}/solver
)

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
set(CMAKE_BUILD_TYPE Release)
