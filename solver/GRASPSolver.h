#pragma once

#include <random>
#include <vector>

#include "AbstractSolver.h"


class GRASPSolver : public AbstractSolver {
public:
    GRASPSolver(int maxIterations = 1000, double alpha = 0.3, int randomSeed = 42);
    
    bool solve(const Formula& formula) override;
    std::vector<int> getModel() const override;

private:
    int maxIterations_;
    double alpha_;
    std::mt19937 rng_;
    
    std::vector<int> greedyRandomizedConstruction(const Formula& formula);
    std::vector<int> localSearch(const Formula& formula, std::vector<int> assignment);
    int evaluateAssignment(const Formula& formula, const std::vector<int>& assignment);
    int countSatisfiedClauses(const Formula& formula, const std::vector<int>& assignment);
};
