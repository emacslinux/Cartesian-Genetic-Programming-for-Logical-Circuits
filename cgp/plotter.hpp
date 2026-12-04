#ifndef PLOTTER_HPP
#define PLOTTER_HPP

#include "model.hpp"

struct CGPPlotter {
	string filename = "output.pdf", active_color = "#0000ff", passive_color = "#ff0000", prog = "dot";
	string grid_plot(PhenoP phenotype, string filename = "", bool active_only = false);
};

#endif
