#include <sstream>

#include "Formula.h"


Formula::Formula(int numVars, const std::vector<std::vector<int>>& clauses)
    : numVars_(numVars), clauses_(clauses) {
}

int Formula::getNumVars() const {
    return numVars_;
}

const std::vector<std::vector<int>>& Formula::getClauses() const {
    return clauses_;
}

bool Formula::isSatisfiedBy(const std::vector<int>& assignment) const {
    for (const auto& clause : clauses_) {
        bool clauseSatisfied = false;
        for (int literal : clause) {
            int var = abs(literal);
            if (var < 1 || var > numVars_) continue;
            
            bool varValue = assignment[var - 1];
            bool literalValue = (literal > 0) ? varValue : !varValue;
            
            if (literalValue) {
                clauseSatisfied = true;
                break;
            }
        }
        if (!clauseSatisfied) {
            return false;
        }
    }
    return true;
}

std::string Formula::toString() const {
    std::ostringstream oss;
    oss << "Formula with " << numVars_ << " variables and " << clauses_.size() << " clauses:\n";
    for (size_t i = 0; i < clauses_.size(); ++i) {
        oss << "Clause " << (i + 1) << ": ";
        for (size_t j = 0; j < clauses_[i].size(); ++j) {
            if (j > 0) oss << " ∨ ";
            oss << clauses_[i][j];
        }
        oss << "\n";
    }
    return oss.str();
}
