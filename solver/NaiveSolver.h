#pragma once

#include "AbstractSolver.h"

class NaiveSolver : public AbstractSolver {
public:
    bool solve(const Formula& formula) override;
    std::vector<int> getModel() const override;

private:
    bool tryAssignment(const Formula& formula, std::vector<int>& assignment, int varIndex);
};
