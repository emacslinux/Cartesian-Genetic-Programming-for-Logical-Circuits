#ifndef MODEL_HPP
#define MODEL_HPP

#include "bases.hpp"

int get_function_arity(Func* f);
void assign_function_arities(vector<Func*>& function_table);
NodeP InputNode(const VV& inputs);
NodeP OutputNode(const VN& inputs);
NodeP FunctionNode(const VN& inputs = {}, Func* function = &default_function);

struct Config : AbstractConfig {
	static int loglevel;
	static string logto;
	void post_init();
	int size() { return pool_shape[0] * pool_shape[1]; }
};

string shape_str(const array<int, 2>& s);

#define OOB(ix) throw IndexError("Index (" + to_string(ix) + ") is out of bounds for shape " + shape_str(config->pool_shape) + ".")

template<class T> struct GridMixin : AbstractGrid {
	vector<T> pool;
	Config* config = NULL;
	shared_ptr<Config> own_config;

	T& operator[](long ix) {
		if (ix < 0) throw IndexError("Indecies must be positive.");
		if (ix >= SZ(pool)) throw IndexError("list index out of range");
		return pool[ix];
	}
	T& operator()(long row, long col) {
		if (col < 0 || col < 0) throw IndexError("Indecies must be positive.");
		else if (row >= config->pool_shape[0] || col >= config->pool_shape[1]) throw IndexError("Indecies out of range.");
		long ix = config->pool_shape[0] * col + row;
		if (ix < 0) ix += pool.size();
		if (ix < 0 || ix >= SZ(pool)) throw IndexError("list index out of range");
		return pool[ix];
	}
	long get_node_column(long ix) { if (ix < 0 || ix >= config->size()) OOB(ix); return ix / config->pool_shape[0]; }
	long get_node_row(long ix) { if (ix < 0 || ix >= config->size()) OOB(ix); return ix % config->pool_shape[0]; }
	vector<T> get_levelback_nodes(long n, int level_back = 1) {
		long col = get_node_column(n);
		return vec_slice(pool, max(col - level_back, 0L) * config->pool_shape[0], col * config->pool_shape[0]);
	}
};

struct Phenotype : AbstractPhenotype, GridMixin<NodeP> {
	Phenotype(Config* cfg = NULL) { config = cfg; }
	using GridMixin<NodeP>::get_node_column;
	using GridMixin<NodeP>::get_node_row;
	using GridMixin<NodeP>::get_levelback_nodes;
	long node_index(NodeP n);
	long get_node_column(NodeP n) { return get_node_column(node_index(n)); }
	long get_node_row(NodeP n) { return get_node_row(node_index(n)); }
	VN get_levelback_nodes(NodeP n, int level_back = 1) { return get_levelback_nodes(node_index(n), level_back); }
	VN active_func_nodes();
	void output_mutate();
	void func_mutate();
	void pool_mutate();
	bool is_valid() { return is_traversable(); }
	void _require_traverse();
	bool _traverse(NodeP node);
	bool is_traversable();
	void refresh_node_states() { _require_traverse(); is_traversable(); }
	void update_inputs(const VV& inputs);
	void reset_eval_statuses(NodeP from_node = NULL);
	VV evaluate(const VV& inputs) { update_inputs(inputs); return evaluate(); }
	VV evaluate();
	PhenoP clone();
	void random_init();
};

struct Evolution : AbstractEvolution {
	VP population;
	Config* config;
	bool init_population;
	unordered_set<double> history;
	Evolution(Config* config, bool init_population = false, VP population = {});
	PhenoP get_random_phenotype();
	void initialize_population();
	VP crossover(PhenoP g1, PhenoP g2, int cutoff = 0);
	VP select();
	bool stop_condition();
	int extend_if_novel(const VP& ext);
	bool append_if_novel(PhenoP phenotype);
	void append_to_history(const VP& phenotypes);
	void rectify_population();
	pair<PhenoP, double> run(int nmax = 100);
	pair<PhenoP, double> get_best_solution();
};

#endif
