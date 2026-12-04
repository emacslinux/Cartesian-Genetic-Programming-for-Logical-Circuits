#ifndef BASES_HPP
#define BASES_HPP

#include "common.hpp"

struct Node;
struct Phenotype;
typedef shared_ptr<Node> NodeP;
typedef shared_ptr<Phenotype> PhenoP;
typedef vector<NodeP> VN;
typedef vector<PhenoP> VP;
typedef vector<Value> VV;

struct Func {
	int arity;
	std::function<Value(VV&)> fn;
	string short_repr;
	Value operator()(VV& args) {
		if (arity != -1 && SZ(args) != arity) throw TypeError("<lambda>() takes " + to_string(arity) + " positional arguments but " + to_string(args.size()) + " were given");
		return fn(args);
	}
};

extern Func default_function, identity_function;

#define INPUT_NODE 0
#define FUNCTION_NODE 1
#define OUTPUT_NODE 2
#define IS_INPUT(n) ((n)->kind == INPUT_NODE)
#define IS_FUNC(n) ((n)->kind == FUNCTION_NODE)
#define IS_OUTPUT(n) ((n)->kind == OUTPUT_NODE)

struct Node : enable_shared_from_this<Node> {
	int kind = FUNCTION_NODE;
	VN inputs;
	Value value, output;
	bool active = false;
	Func* function = &default_function;
	bool evaluated = false, visited = false;

	Value evaluate();
	string short_repr();
	NodeP clone();
	int input_size() { return inputs.size(); }
	void set_inputs(const VN& in);
	void set_inputs(const VV& in);
};

struct AbstractConfig {
	int input_size = 1;
	array<int, 2> pool_shape = {{1, 1}};
	int output_size = 1, level_back = 0;
	vector<Func*> function_table = {&identity_function};
	double mutation_rate = 0.01, output_mutation_rate = 0.01, func_mutation_rate = 0.01, conn_mutation_rate = 0.01, crossover_prob = 0.1;
	int max_iterations = 100, max_population_size = 50;
	double initialization_prob = 0.9;
	std::function<double(Phenotype*)> novelty_function = [](Phenotype*) { return 1.0; };
	std::function<bool(Phenotype*, VP&)> select_criterion = [](Phenotype*, VP&) { return false; };
	std::function<bool(Phenotype*)> stop_criterion;
	std::function<double(Phenotype*)> metric;
	virtual ~AbstractConfig() {}
};

struct AbstractGrid {};

struct AbstractPhenotype {
	VN inputs, outputs;
	virtual VN active_func_nodes() = 0;
	virtual void output_mutate() = 0;
	virtual void pool_mutate() = 0;
	virtual void func_mutate() = 0;
	void mutate() { func_mutate(); pool_mutate(); output_mutate(); }
	virtual bool is_valid() = 0;
	virtual bool is_traversable() = 0;
	virtual void refresh_node_states() = 0;
	virtual void update_inputs(const VV& inputs) = 0;
	virtual void reset_eval_statuses(NodeP from_node = NULL) = 0;
	virtual VV evaluate(const VV& inputs) = 0;
	virtual PhenoP clone() = 0;
	virtual void random_init() = 0;
	virtual ~AbstractPhenotype() {}
};

struct AbstractEvolution {
	virtual PhenoP get_random_phenotype() = 0;
	virtual void initialize_population() = 0;
	virtual VP crossover(PhenoP g1, PhenoP g2, int cutoff = 0) = 0;
	virtual VP select() = 0;
	virtual bool stop_condition() = 0;
	virtual int extend_if_novel(const VP& ext) = 0;
	virtual bool append_if_novel(PhenoP phenotype) = 0;
	virtual void append_to_history(const VP& phenotypes) = 0;
	virtual void rectify_population() = 0;
	virtual pair<PhenoP, double> run(int nmax = 100) = 0;
	virtual pair<PhenoP, double> get_best_solution() = 0;
	virtual ~AbstractEvolution() {}
};

#endif
