#include <chrono>
#include <iostream>
#include <sstream>

#include "SolverRunner.h"


SolverResult SolverRunner::run(AbstractSolver& solver, const Formula& formula) {
    SolverResult result;
    
    try {
        auto start = std::chrono::high_resolution_clock::now();
        
        result.result = solver.solve(formula);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        result.timeMs = duration.count() / 1000.0;
        
        if (result.result) {
            result.model = solver.getModel();
            result.modelValid = validateModel(formula, result.model);
        } else
            result.modelValid = true;

    } catch (const std::exception& e) {
        result.error = e.what();
        result.result = false;
        result.modelValid = false;
        result.timeMs = 0.0;
    }
    
    return result;
}

void SolverRunner::printResult(const SolverResult& result, const std::string& solverName) {
    printResult(result, solverName, "");
}

void SolverRunner::printResult(const SolverResult& result, const std::string& solverName, 
                              const std::string& parameters) {
    std::cout << BOLD << BLUE << "Solver: " << RESET << solverName << std::endl;

    std::cout << BOLD << "Result: " << RESET;
    if (result.result)
        std::cout << GREEN << "SAT" << RESET;
    else
        std::cout << RED << "UNSAT" << RESET;
    std::cout << std::endl;

    std::cout << ITALIC << "Time: " << result.timeMs << " ms"
              << RESET << std::endl;

    if (!parameters.empty())
        std::cout << "Parameters: " << parameters << std::endl;
    
    if (!result.error.empty())
        std::cout << RED << "Error: " << RESET << result.error << std::endl;
    
    if (result.result && !result.model.empty()) {
        std::cout << "Model: " << formatModel(result.model) << std::endl;
        
        if (result.modelValid)
            std::cout << GREEN << "✓ Model validation: PASSED" << RESET << std::endl;
        else
            std::cout << RED << "✗ Model validation: FAILED" << RESET << std::endl;
    }
}

bool SolverRunner::validateModel(const Formula& formula, const std::vector<int>& model) {
    return formula.isSatisfiedBy(model);
}

void SolverRunner::printCompactResult(const SolverResult& result, const std::string& solverName, bool expectedResult) {
    std::cout << solverName << ": ";
    
    if (result.result)
        std::cout << GREEN << "SAT" << RESET;
    else
        std::cout << RED << "UNSAT" << RESET;
    
    std::cout << " (" << result.timeMs << " ms)";
    
    bool passed = (result.result == expectedResult);
    if (passed)
        std::cout << " " << GREEN << "✓" << RESET;
    else
        std::cout << " " << RED << "✗" << RESET;
    
    if (result.result && !result.modelValid)
        std::cout << " " << RED << "[INVALID MODEL]" << RESET;
    
    std::cout << std::endl;
}

std::string SolverRunner::formatModel(const std::vector<int>& model) {
    std::ostringstream oss;
    for (size_t i = 0; i < model.size(); ++i) {
        oss << "x" << (i + 1) << "=" << model[i];
        if (i < model.size() - 1)
            oss << ", ";
    }
    return oss.str();
}
