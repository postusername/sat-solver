#include <algorithm>
#include <climits>

#include "GRASPSolver.h"


GRASPSolver::GRASPSolver(int maxIterations, double alpha, int randomSeed)
    : maxIterations_(maxIterations), alpha_(alpha), rng_(randomSeed) {
}

bool GRASPSolver::solve(const Formula& formula) {
    solved_ = false;
    model_.clear();
    
    int numVars = formula.getNumVars();
    if (numVars == 0) {
        return true;
    }
    
    std::vector<int> bestAssignment;
    int bestUnsatisfied = INT_MAX;
    
    for (int iter = 0; iter < maxIterations_; ++iter) {
        std::vector<int> assignment = greedyRandomizedConstruction(formula);
        assignment = localSearch(formula, assignment);

        int unsatisfied = evaluateAssignment(formula, assignment);
        if (unsatisfied < bestUnsatisfied) {
            bestUnsatisfied = unsatisfied;
            bestAssignment = assignment;
            
            if (unsatisfied == 0) {
                solved_ = true;
                model_ = assignment;
                return true;
            }
        }
    }

    if (bestUnsatisfied < INT_MAX) {
        model_ = bestAssignment;
        solved_ = (bestUnsatisfied == 0);
    }
    
    return solved_;
}

std::vector<int> GRASPSolver::getModel() const {
    return model_;
}

std::vector<int> GRASPSolver::greedyRandomizedConstruction(const Formula& formula) {
    int numVars = formula.getNumVars();
    std::vector<int> assignment(numVars, -1);
    std::vector<bool> assigned(numVars, false);
    
    while (true) {
        std::vector<std::pair<int, int>> gains;

        for (int var = 0; var < numVars; ++var) {
            if (assigned[var]) continue;
            
            int gainTrue = 0, gainFalse = 0;

            assignment[var] = 1;
            gainTrue = countSatisfiedClauses(formula, assignment);
            assignment[var] = -1;

            assignment[var] = 0;
            gainFalse = countSatisfiedClauses(formula, assignment);
            assignment[var] = -1;
            
            int maxGain = std::max(gainTrue, gainFalse);
            gains.push_back({var, maxGain});
        }
        
        if (gains.empty()) break;

        std::sort(gains.begin(), gains.end(), 
                 [](const auto& a, const auto& b) { return a.second > b.second; });
        
        int maxGain = gains[0].second;
        int minGain = gains.back().second;
        int threshold = minGain + static_cast<int>(alpha_ * (maxGain - minGain));
        
        std::vector<int> rcl;
        for (const auto& gain : gains) {
            if (gain.second >= threshold) {
                rcl.push_back(gain.first);
            }
        }
        

        std::uniform_int_distribution<int> dist(0, rcl.size() - 1);
        int selectedVar = rcl[dist(rng_)];
        assignment[selectedVar] = 1;
        int gainTrue = 0, gainFalse = 0;
        
        assignment[selectedVar] = 1;
        gainTrue = countSatisfiedClauses(formula, assignment);
        assignment[selectedVar] = 0;
        gainFalse = countSatisfiedClauses(formula, assignment);
        
        assignment[selectedVar] = (gainTrue >= gainFalse) ? 1 : 0;
        assigned[selectedVar] = true;
    }

    std::uniform_int_distribution<int> dist(0, 1);
    for (int var = 0; var < numVars; ++var) {
        if (assignment[var] == -1) {
            assignment[var] = dist(rng_);
        }
    }
    
    return assignment;
}

std::vector<int> GRASPSolver::localSearch(const Formula& formula, std::vector<int> assignment) {
    int numVars = formula.getNumVars();
    bool improved = true;
    
    while (improved) {
        improved = false;
        int currentUnsatisfied = evaluateAssignment(formula, assignment);
        
        for (int var = 0; var < numVars; ++var) {
            assignment[var] = 1 - assignment[var];
            int newUnsatisfied = evaluateAssignment(formula, assignment);
            
            if (newUnsatisfied < currentUnsatisfied) {
                currentUnsatisfied = newUnsatisfied;
                improved = true;
            } else
                assignment[var] = 1 - assignment[var];
        }
    }
    
    return assignment;
}

int GRASPSolver::evaluateAssignment(const Formula& formula, const std::vector<int>& assignment) {
    int totalClauses = formula.getClauses().size();
    int satisfiedClauses = countSatisfiedClauses(formula, assignment);
    return totalClauses - satisfiedClauses;
}

int GRASPSolver::countSatisfiedClauses(const Formula& formula, const std::vector<int>& assignment) {
    int count = 0;
    const auto& clauses = formula.getClauses();
    
    for (const auto& clause : clauses) {
        bool clauseSatisfied = false;
        for (int literal : clause) {
            int var = abs(literal);
            if (var < 1 || var > assignment.size()) continue;
            if (assignment[var - 1] == -1) continue;
            
            bool varValue = assignment[var - 1];
            bool literalValue = (literal > 0) ? varValue : !varValue;
            
            if (literalValue) {
                clauseSatisfied = true;
                break;
            }
        }
        if (clauseSatisfied) {
            count++;
        }
    }
    
    return count;
}
