#pragma once

#include <vector>

#include "Formula.h"


class AbstractSolver {
public:
    virtual ~AbstractSolver() = default;
    
    virtual bool solve(const Formula& formula) = 0;
    virtual std::vector<int> getModel() const = 0;
    
protected:
    bool solved_ = false;
    std::vector<int> model_;
};
