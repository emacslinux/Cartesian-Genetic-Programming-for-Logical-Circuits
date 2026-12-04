#include "../cgp/model.hpp"
#include "../cgp/plotter.hpp"

VV inputs = {1, 2.0};
double precision = 1e-10;

// labels are what the python scraped out of its own source code, trailing comma and all
Func f_add = {2, [](VV& x) { return x[0] + x[1]; }, "x1 + x2,"};
Func f_sqrt = {1, [](VV& x) { return sqrt(abs(x[0])); }, "np.sqrt(abs(x1))"};
vector<Func*> function_table = {&f_add, &f_sqrt};

double metric(Phenotype* p) { return fabs(p->evaluate(inputs)[0][0] - CGP_PI); }

bool select_criterion(Phenotype* p, VP& pop) {
	vector<double> r;
	for (auto& q : pop) r.PB(metric(q.get()));
	return metric(p) <= percentile(r, 25);
}

bool stop_criterion(Phenotype* p) { return metric(p) < precision; }

CGPPlotter plotter;

int main() {
	// rng_seed(42);
	Config cfg;
	cfg.pool_shape = {{2, 20}};
	cfg.input_size = 2;
	cfg.output_size = 1;
	cfg.conn_mutation_rate = cfg.func_mutation_rate = cfg.output_mutation_rate = 0.5;
	cfg.function_table = function_table;
	cfg.crossover_prob = 0.5;
	cfg.max_iterations = 2000;
	cfg.max_population_size = 50;
	cfg.novelty_function = cfg.metric = metric;
	cfg.select_criterion = select_criterion;
	cfg.stop_criterion = stop_criterion;
	cfg.post_init();
	Evolution ev(&cfg, true);
	cout << "Computations started ..." << endl;
	auto res = ev.run(500);
	plotter = CGPPlotter();
	plotter.grid_plot(res.first, "./best_pi.pdf", true);
	cout << "Computations completed: accuracy = " << num_str(res.second) << endl;
	return 0;
}
