# GRASP solver for 3-SAT

Build:
```
git clone https://github.com/postusername/sat-solver
cd sat-solver
cmake --build build
cd build
make
./test_solver
```

Run:
```
./build/sat_solver <cnf_file> [options]
Arguments:
  <cnf_file>                CNF file or .tar.gz archive
  --solver <naive|grasp>    Choose solver (default: naive)
  --max-iter <N>            Max iterations for GRASP (default: 1000)
  --alpha <value>           Alpha parameter for GRASP (default: 0.3)
  --seed <N>                Random seed for GRASP (default: 42)
```
