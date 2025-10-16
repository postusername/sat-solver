#pragma once

#include <string>
#include <vector>


class Formula {
public:
    Formula(int numVars, const std::vector<std::vector<int>>& clauses);
    
    int getNumVars() const;
    const std::vector<std::vector<int>>& getClauses() const;
    
    bool isSatisfiedBy(const std::vector<int>& assignment) const;
    
    std::string toString() const;

private:
    int numVars_;
    std::vector<std::vector<int>> clauses_;
};
