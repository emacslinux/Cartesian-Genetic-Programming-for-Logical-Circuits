# Makefile for the C++ port of cgp. Builds the two examples into bin/.
#   make         build everything
#   make pi      build + run the pi example
#   make sym     build + run the symbolic regression example
#   make clean   wipe obj/ and bin/
# On MinGW the command is mingw32-make.

CXX       = g++
CXXFLAGS  = -std=c++11 -O2 -Wall

# windows: exes get .exe, and get linked statically so they don't need MinGW's dlls around
EXE      := $(if $(filter Windows_NT,$(OS)),.exe,)
LDFLAGS  := $(if $(filter Windows_NT,$(OS)),-static,)
LIB_OBJS  = obj/common.o obj/model.o obj/plotter.o
HEADERS   = cgp/common.hpp cgp/bases.hpp cgp/model.hpp cgp/plotter.hpp

# make sure obj/ and bin/ exist. mkdir complains about the ones that are already there,
# so its output just gets swallowed. hacky, but works from cmd and from sh
_MKDIRS  := $(shell mkdir obj bin 2>&1)

all: bin/example_pi$(EXE) bin/example_sym$(EXE)

# every object depends on every header. lazy, but the whole thing is tiny
obj/%.o: cgp/%.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/example_%.o: examples/example_%.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

bin/example_pi$(EXE): obj/example_pi.o $(LIB_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

bin/example_sym$(EXE): obj/example_sym.o $(LIB_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

pi: bin/example_pi$(EXE)
	bin/example_pi$(EXE)

sym: bin/example_sym$(EXE)
	bin/example_sym$(EXE)

# rm is for sh, rmdir is for cmd. one of the two fails every time, hence the dashes
clean:
	-rm -rf obj bin
	-rmdir /s /q obj bin

.PHONY: all pi sym clean
