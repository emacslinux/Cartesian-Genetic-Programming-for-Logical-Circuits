C++ Genetic algorithm for digital logic circuits

## Building

CMake:
```
cmake -S . -B build
cmake --build build --config Release
```
MingW:
```
mingw32-make
mingw32-make pi
mingw32-make sym
```

G++:
```
g++ -std=c++11 -O2 -static cgp/common.cpp cgp/model.cpp cgp/plotter.cpp examples/example_pi.cpp -o example_pi.exe
g++ -std=c++11 -O2 -static cgp/common.cpp cgp/model.cpp cgp/plotter.cpp examples/example_sym.cpp -o example_sym.exe
.\example_pi
.\example_sym
```
