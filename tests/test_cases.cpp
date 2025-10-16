#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "GRASPSolver.h"
#include "NaiveSolver.h"
#include "Parser.h"
#include "SolverRunner.h"


struct TestResult {
    bool result;
    double timeMs;
    std::vector<int> model;
    bool passed;
    bool modelValid;
};

TestResult runSolverTest(const std::string& filename, bool expectedResult, 
                        std::unique_ptr<AbstractSolver> solver, const std::string& solverName) {
    TestResult testResult;
    
    try {
        Formula formula = Parser::parse(filename);
        
        SolverRunner runner;
        SolverResult result = runner.run(*solver, formula);
        
        testResult.result = result.result;
        testResult.timeMs = result.timeMs;
        testResult.passed = (result.result == expectedResult);
        testResult.model = result.model;
        testResult.modelValid = result.modelValid;

        std::cout << "  ";
        runner.printCompactResult(result, solverName, expectedResult);
        
    } catch (const std::exception& e) {
        std::cout << "  " << solverName << ": Error - " << e.what() << " ✗" << std::endl;
        testResult.passed = false;
        testResult.modelValid = false;
    }
    
    return testResult;
}

void runTest(const std::string& filename, bool expectedResult) {
    std::cout << "Testing: " << filename << std::endl;
    std::cout << "Expected: " << (expectedResult ? "SAT" : "UNSAT") << std::endl;

    auto naiveSolver = std::make_unique<NaiveSolver>();
    auto graspSolver = std::make_unique<GRASPSolver>(1000, 0.3, 42);
    
    TestResult naiveResult = runSolverTest(filename, expectedResult, std::move(naiveSolver), "Naive");
    TestResult graspResult = runSolverTest(filename, expectedResult, std::move(graspSolver), "GRASP");
    
    if (naiveResult.result && !naiveResult.model.empty()) {
        std::cout << "  Naive Model: ";
        for (size_t i = 0; i < naiveResult.model.size(); ++i) {
            std::cout << "x" << (i + 1) << "=" << naiveResult.model[i];
            if (i < naiveResult.model.size() - 1) std::cout << ", ";
        }
        if (!naiveResult.modelValid) {
            std::cout << " [INVALID]";
        }
        std::cout << std::endl;
    }
    
    if (graspResult.result && !graspResult.model.empty()) {
        std::cout << "  GRASP Model: ";
        for (size_t i = 0; i < graspResult.model.size(); ++i) {
            std::cout << "x" << (i + 1) << "=" << graspResult.model[i];
            if (i < graspResult.model.size() - 1) std::cout << ", ";
        }
        if (!graspResult.modelValid) {
            std::cout << " [INVALID]";
        }
        std::cout << std::endl;
    }

    if (naiveResult.passed && graspResult.passed && naiveResult.timeMs > 0) {
        double speedup = naiveResult.timeMs / graspResult.timeMs;
        std::cout << "  Speedup: " << speedup << "x" << std::endl;
    }
    
    std::cout << std::endl;
}

void createLargeTestFile(const std::string& filename, int numVars, int numClauses, bool satisfiable) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot create test file: " + filename);
    }
    
    file << "p cnf " << numVars << " " << numClauses << std::endl;
    
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> varDist(1, numVars);
    std::uniform_int_distribution<int> signDist(0, 1);
    
    for (int i = 0; i < numClauses; ++i) {
        for (int j = 0; j < 3; ++j) {
            int var = varDist(rng);
            int sign = signDist(rng) ? 1 : -1;
            file << (sign * var) << " ";
        }
        file << "0" << std::endl;
    }
    
    file.close();
}

void runLargeTests() {
    std::cout << "=== Large Scale Tests ===" << std::endl;

    std::vector<std::pair<int, int>> testCases = {
        {10, 30},   // 10 переменных, 30 дизъюнктов
        {15, 50},   // 15 переменных, 50 дизъюнктов
        {20, 80},   // 20 переменных, 80 дизъюнктов
        {25, 100},  // 25 переменных, 100 дизъюнктов
        {30, 120}   // 30 переменных, 120 дизъюнктов
    };
    
    for (const auto& testCase : testCases) {
        int numVars = testCase.first;
        int numClauses = testCase.second;
        std::string filename = "tests/sample_cnf/large_" + std::to_string(numVars) + "vars.cnf";
        
        std::cout << "Creating large test: " << numVars << " variables, " << numClauses << " clauses" << std::endl;
        createLargeTestFile(filename, numVars, numClauses, true);

        std::cout << "Testing large formula: " << filename << std::endl;
        
        auto naiveSolver = std::make_unique<NaiveSolver>();
        auto graspSolver = std::make_unique<GRASPSolver>(1000, 0.3, 42);
        
        TestResult naiveResult = runSolverTest(filename, true, std::move(naiveSolver), "Naive");
        TestResult graspResult = runSolverTest(filename, true, std::move(graspSolver), "GRASP");
        
        if (naiveResult.passed && graspResult.passed && naiveResult.timeMs > 0) {
            double speedup = naiveResult.timeMs / graspResult.timeMs;
            std::cout << "  Speedup: " << speedup << "x" << std::endl;
        }
        
        std::cout << std::endl;
    }
}

int main() {
    std::cout << "=== SAT Solver Tests ===" << std::endl;

    runTest("tests/sample_cnf/sat_simple.cnf", true);
    runTest("tests/sample_cnf/unsat_simple.cnf", false);
    runTest("tests/sample_cnf/sat_medium.cnf", true);

    std::cout << "=== Performance Test ===" << std::endl;
    std::cout << "Testing: tests/sample_cnf/performance_test.cnf" << std::endl;
    std::cout << "Expected: SAT" << std::endl;
    
    auto naiveSolver = std::make_unique<NaiveSolver>();
    auto graspSolver = std::make_unique<GRASPSolver>(2000, 0.3, 42);
    
    TestResult naiveResult = runSolverTest("tests/sample_cnf/performance_test.cnf", true, std::move(naiveSolver), "Naive");
    TestResult graspResult = runSolverTest("tests/sample_cnf/performance_test.cnf", true, std::move(graspSolver), "GRASP");
    
    if (naiveResult.passed && graspResult.passed && naiveResult.timeMs > 0) {
        double speedup = naiveResult.timeMs / graspResult.timeMs;
        std::cout << "  Speedup: " << speedup << "x" << std::endl;
    }
    std::cout << std::endl;
    
    runLargeTests();
    
    return 0;
}
