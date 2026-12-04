#include "../cgp/model.hpp"
#include "../cgp/plotter.hpp"

double accuracy = 1e-5;
int num_points = 20;
VV input_x;
Value output_y;

Value unknown_function(Value x) { for (auto& v : x) v = v * (v - 1) - 1; return x; }

double metric(Phenotype* p) {
	double s = 0;
	for (auto& o : p->evaluate(input_x)) for (double d : o - output_y) s += d * d;
	return sqrt(s);
}

bool stop_criterion(Phenotype* p) { return metric(p) < accuracy; }

bool select_criterion(Phenotype* p, VP& pop) {
	vector<double> r;
	for (auto& q : pop) r.PB(metric(q.get()));
	return metric(p) < percentile(r, 25);
}

Value div_func(VV& x) {
	for (double v : x[1]) if (v == 0) return Value(vector<double>(x[0].size(), 1.0));
	return x[0] / x[1];
}

// same deal with the labels as in example_pi
Func f_add = {2, [](VV& x) { return x[0] + x[1]; }, "x1 + x2,"};
Func f_sub = {2, [](VV& x) { return x[0] - x[1]; }, "x1 - x2,"};
Func f_mul = {2, [](VV& x) { return x[0] * x[1]; }, "x1 * x2,"};
Func f_div = {2, div_func, "x1 / x2"};
vector<Func*> function_table = {&f_add, &f_sub, &f_mul, &f_div};

int main() {
	Value xs;
	FOR(i, 0, num_points) xs.PB(0.1 * (i - num_points / 2.0));
	input_x = {xs};
	output_y = unknown_function(input_x[0]);
	Config cfg;
	cfg.pool_shape = {{1, 100}};
	cfg.input_size = cfg.output_size = 1;
	cfg.conn_mutation_rate = cfg.func_mutation_rate = cfg.output_mutation_rate = cfg.crossover_prob = 0.5;
	cfg.function_table = function_table;
	cfg.max_iterations = 2000;
	cfg.max_population_size = 100;
	cfg.novelty_function = cfg.metric = metric;
	cfg.select_criterion = select_criterion;
	cfg.stop_criterion = stop_criterion;
	cfg.post_init();
	Evolution ev(&cfg, true);
	cout << "Computations started ..." << endl;
	auto res = ev.run();
	CGPPlotter plotter;
	plotter.grid_plot(res.first, "best_symbolic.pdf", true);
	cout << "Computations completed: accuracy = " << num_str(res.second) << endl;
	return 0;
}
