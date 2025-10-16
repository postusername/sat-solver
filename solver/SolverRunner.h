#pragma once

#include <string>
#include <vector>

#include "AbstractSolver.h"
#include "Formula.h"

struct SolverResult {
    bool result;           // SAT/UNSAT
    double timeMs;         // время выполнения
    std::vector<int> model;
    bool modelValid;       // проверка модели
    std::string error;
};

class SolverRunner {
public:
    SolverResult run(AbstractSolver& solver, const Formula& formula);
    void printResult(const SolverResult& result, const std::string& solverName);
    void printResult(const SolverResult& result, const std::string& solverName, 
                    const std::string& parameters = "");
    void printCompactResult(const SolverResult& result, const std::string& solverName, bool expectedResult);

private:
    bool validateModel(const Formula& formula, const std::vector<int>& model);
    std::string formatModel(const std::vector<int>& model);

    static constexpr const char* RESET = "\033[0m";
    static constexpr const char* BOLD = "\033[1m";
    static constexpr const char* BLUE = "\033[34m";
    static constexpr const char* GREEN = "\033[32m";
    static constexpr const char* RED = "\033[31m";
    static constexpr const char* ITALIC = "\033[3m";
};
