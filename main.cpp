#include <iostream>
#include <memory>
#include <string>


#include "GRASPSolver.h"
#include "InputHandler.h"
#include "NaiveSolver.h"
#include "Parser.h"
#include "SolverRunner.h"


void printUsage(const char* programName) {
    std::cerr << "Usage: " << programName << " <cnf_file> [options]\n";
    std::cerr << "Options:\n";
    std::cerr << "  --solver <naive|grasp>    Choose solver (default: naive)\n";
    std::cerr << "  --max-iter <N>            Max iterations for GRASP (default: 1000)\n";
    std::cerr << "  --alpha <value>           Alpha parameter for GRASP (default: 0.3)\n";
    std::cerr << "  --seed <N>                Random seed for GRASP (default: 42)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 0;
    }
    
    std::string filename = argv[1];
    std::string solverType = "naive";
    int maxIter = 1000;
    double alpha = 0.3;
    int seed = 42;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--solver" && i + 1 < argc) {
            solverType = argv[++i];
            if (solverType != "naive" && solverType != "grasp") {
                std::cerr << "Error: Invalid solver type. Use 'naive' or 'grasp'.\n";
                return 1;
            }
        } else if (arg == "--max-iter" && i + 1 < argc) {
            maxIter = std::stoi(argv[++i]);
            if (maxIter <= 0) {
                std::cerr << "Error: Max iterations must be positive.\n";
                return 1;
            }
        } else if (arg == "--alpha" && i + 1 < argc) {
            alpha = std::stod(argv[++i]);
            if (alpha < 0.0 || alpha > 1.0) {
                std::cerr << "Error: Alpha must be between 0.0 and 1.0.\n";
                return 1;
            }
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = std::stoi(argv[++i]);
        } else {
            std::cerr << "Error: Unknown option " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }
    
    try {
        auto cnfFiles = InputHandler::loadInput(filename);

        std::unique_ptr<AbstractSolver> solver;
        if (solverType == "grasp") {
            solver = std::make_unique<GRASPSolver>(maxIter, alpha, seed);
        } else {
            solver = std::make_unique<NaiveSolver>();
        }
        

        std::string parameters;
        if (solverType == "grasp") {
            parameters = "maxIter=" + std::to_string(maxIter) + 
                        ", alpha=" + std::to_string(alpha) + 
                        ", seed=" + std::to_string(seed);
        }
        
        SolverRunner runner;
        
        for (size_t i = 0; i < cnfFiles.size(); ++i) {
            const auto& cnfFile = cnfFiles[i];

            if (cnfFiles.size() > 1) {
                std::cout << "\n" << std::string(60, '=') << std::endl;
                std::cout << "File: " << cnfFile.filename << " (" << (i + 1) << "/" << cnfFiles.size() << ")" << std::endl;
                std::cout << std::string(60, '=') << std::endl;
            }
            
            Formula formula = Parser::parseFromString(cnfFile.content);
            SolverResult result = runner.run(*solver, formula);
            runner.printResult(result, solverType, parameters);
            std::cout.flush();
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
