#include "NaiveSolver.h"

bool NaiveSolver::solve(const Formula& formula) {
    solved_ = false;
    model_.clear();
    
    int numVars = formula.getNumVars();
    std::vector<int> assignment(numVars, 0);
    
    solved_ = tryAssignment(formula, assignment, 0);
    if (solved_)
        model_ = assignment;
    
    return solved_;
}

std::vector<int> NaiveSolver::getModel() const {
    return model_;
}

bool NaiveSolver::tryAssignment(const Formula& formula, std::vector<int>& assignment, int varIndex) {
    if (varIndex == assignment.size())
        return formula.isSatisfiedBy(assignment);

    assignment[varIndex] = 0;
    if (tryAssignment(formula, assignment, varIndex + 1))
        return true;

    assignment[varIndex] = 1;
    if (tryAssignment(formula, assignment, varIndex + 1))
        return true;
    
    return false;
}
