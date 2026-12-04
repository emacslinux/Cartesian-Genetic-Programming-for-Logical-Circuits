#include "model.hpp"

Func default_function = {1, [](VV&) -> Value { return Value(0); }, "0"};
Func identity_function = {1, [](VV& x) -> Value { return x[0]; }, "x, )"};
int Config::loglevel = 40;
string Config::logto = "";

int get_function_arity(Func* f) { return f->arity; }
void assign_function_arities(vector<Func*>& function_table) { for (auto f : function_table) f->arity = get_function_arity(f); }
string shape_str(const array<int, 2>& s) { return "(" + to_string(s[0]) + ", " + to_string(s[1]) + ")"; }

static NodeP mknode(int kind) { NodeP n = make_shared<Node>(); n->kind = kind; return n; }
NodeP InputNode(const VV& inputs) { NodeP n = mknode(INPUT_NODE); n->set_inputs(inputs); n->active = true; return n; }
NodeP OutputNode(const VN& inputs) { NodeP n = mknode(OUTPUT_NODE); n->set_inputs(inputs); n->active = true; return n; }
NodeP FunctionNode(const VN& inputs, Func* function) { NodeP n = mknode(FUNCTION_NODE); n->inputs = inputs; n->function = function; return n; }

void Node::set_inputs(const VN& in) {
	if (IS_OUTPUT(this)) for (auto& x : in) if (!x || (!IS_FUNC(x) && !IS_INPUT(x))) throw TypeError("Inputs in output nodes should be instances of FunctionNode or InputNode");
	if (!IS_FUNC(this) && in.size() != 1) throw ValueError("Length of input or output nodes should be equal 1.");
	inputs = in;
}

void Node::set_inputs(const VV& in) {
	if (in.size() != 1) throw ValueError("Length of input or output nodes should be equal 1.");
	value = in[0];
}

Value Node::evaluate() {
	if (kind == INPUT_NODE) { evaluated = true; return output = value; }
	if (kind == OUTPUT_NODE) { output = inputs[0]->evaluate(); evaluated = true; return output; }
	if (evaluated) return output;
	VV args;
	for (auto& n : inputs) args.PB(n->evaluated ? n->output : n->evaluate());
	output = (*function)(args);
	evaluated = true;
	return output;
}

string Node::short_repr() { return kind == INPUT_NODE ? value_str(value) : kind == OUTPUT_NODE ? to_string((uintptr_t)inputs[0].get()) : function->short_repr; }

static NodeP deepcopy(const NodeP& n, map<Node*, NodeP>& memo) {
	if (!n) return n;
	if (memo.count(n.get())) return memo[n.get()];
	NodeP c = memo[n.get()] = make_shared<Node>(*n);
	for (auto& x : c->inputs) x = deepcopy(x, memo);
	return c;
}

NodeP Node::clone() { map<Node*, NodeP> memo; return deepcopy(shared_from_this(), memo); }

void Config::post_init() {
	log_level = loglevel; log_targets.PB(logto); log_ready = true;
	if (!level_back) level_back = pool_shape[1] - 1;
	if (conn_mutation_rate >= 1.0 || conn_mutation_rate < 0.0) throw ValueError("Connection mutation rate is not in [0, 1).");
	if (func_mutation_rate >= 1.0 || func_mutation_rate < 0.0) throw ValueError("Function mutation rate is not in [0, 1).");
	if (output_mutation_rate >= 1.0 || output_mutation_rate < 0.0) throw ValueError("Output mutation rate is not in [0, 1).");
	if (level_back < 0) throw IndexError("Level-back attribute should be non-negative 0. level_back = " + to_string(level_back) + ".");
	assign_function_arities(function_table);
}

long Phenotype::node_index(NodeP n) {
	if (!n || !IS_FUNC(n)) throw TypeError("Illegal type of the function argument.");
	return index_of(pool, n);
}

VN Phenotype::active_func_nodes() {
	for (auto& o : outputs) if (!o->visited) { refresh_node_states(); break; }
	VN r;
	for (auto& n : pool) if (n->active) r.PB(n);
	return r;
}

void Phenotype::output_mutate() {
	int cnt = (int)(config->output_size * config->output_mutation_rate);
	if (cnt <= 0) { LOG(20, "Phenotype (id=" << (uintptr_t)this << "): output mutate: nothing to mutate."); return; }
	LOG(20, "Phenotype (id=" << (uintptr_t)this << "): output mutate started. " << cnt << " nodes will be changed.");
	VN ok, act;
	int got = 0;
	for (auto& n : vec_slice(pool, -config->level_back * config->pool_shape[0])) {
		if (!got) act = active_func_nodes(), got = 1;
		if (contains(act, n)) ok.PB(n);
	}
	extend(ok, inputs);
	for (auto& o : rng_sample(outputs, cnt)) { o->set_inputs(VN{rng_choice(ok)}); o->evaluated = false; }
	refresh_node_states();
}

void Phenotype::func_mutate() {
	int cnt = (int)(active_func_nodes().size() * config->func_mutation_rate);
	if (cnt > 0) {
		LOG(20, "Phenotype (id=" << (uintptr_t)this << "): function mutate started. " << cnt << " nodes will be changed.");
		for (auto& it : rng_sample(active_func_nodes(), cnt)) {
			int a = it->function->arity;
			vector<Func*> fs;
			for (auto f : config->function_table) if (f->arity == a || a == -1 || f->arity == -1) fs.PB(f);
			if (fs.size()) { it->function = rng_choice(fs); reset_eval_statuses(it); }
		}
	} else LOG(20, "Phenotype (id=" << (uintptr_t)this << "): function mutate: nothing to mutate.");
}

void Phenotype::pool_mutate() {
	int tot = 0, n_mut = 1, lb = config->level_back, nr = config->pool_shape[0], nc = config->pool_shape[1];
	bool done = false;
	for (auto& n : pool) tot += n->input_size();
	int todo = (int)(tot * config->conn_mutation_rate);
	if (todo <= 0) { LOG(20, "Phenotype (id=" << (uintptr_t)this << "): pool mutate: nothing to mutate."); return; }
	LOG(20, "Phenotype (id=" << (uintptr_t)this << "): pool mutate started. " << todo << " nodes will be changed.");
	while (n_mut <= todo) {
		done = false;
		for (int tries = 0; !done && tries < 100; ) {
			tries++;
			if (active_func_nodes().empty()) break;
			NodeP a = rng_choice(active_func_nodes()), b = rng_choice(active_func_nodes());
			if (a == b) continue;
			VN fa, fb;
			for (auto& x : a->inputs) if (IS_INPUT(x) || (get_node_column(b) - lb < get_node_column(x) && get_node_column(x) < get_node_column(b))) fa.PB(x);
			for (auto& x : b->inputs) if (IS_INPUT(x) || (get_node_column(a) - lb < get_node_column(x) && get_node_column(x) < get_node_column(a))) fb.PB(x);
			if (fa.size() && fb.size()) {
				int i1 = rng_randint(0, SZ(a->inputs) - 1), i2 = rng_randint(0, SZ(b->inputs) - 1);
				a->inputs[i1] = rng_choice(fb);
				b->inputs[i2] = rng_choice(fa);
				refresh_node_states();
				n_mut += 2;
				done = true;
			}
		}
		if (active_func_nodes().size()) {
			NodeP a = rng_choice(active_func_nodes());
			if (a->function->arity > 1 || a->function->arity == -1) { rng_shuffle(a->inputs); if (!done) reset_eval_statuses(a); n_mut++; }
		}
		VN na;
		for (auto& x : pool) if (x->active == false) na.PB(x);
		if (na.empty()) continue;
		NodeP nn = rng_choice(na);
		VN ok, tmp = concat(get_levelback_nodes(nn, lb), inputs);
		for (auto& x : tmp) if (x->active) ok.PB(x);
		extend(ok, inputs);
		int ar = nn->function->arity;
		if (ar == -1) ar = rng_randint(1, ok.size());
		nn->inputs = rng_sample(ok, ar);
		VN rest;
		for (auto& x : vec_slice(pool, min(get_node_column(nn) + 1, (long)nc - 1) * nr)) if (x->active) rest.PB(x);
		extend(rest, outputs);
		rng_choice(rest)->inputs[0] = nn;
		if (!done) reset_eval_statuses(nn);
		n_mut++;
		if (!is_traversable()) { LOG(40, "Phenotype became not traversable during mutation.This is unexpected behavior..."); throw CgpException("Something went wrong..."); }
	}
	if (done) reset_eval_statuses();
}

void Phenotype::_require_traverse() {
	for (auto& n : outputs) n->visited = n->active = false;
	for (auto& n : pool) n->active = n->visited = false;
	for (auto& n : inputs) n->visited = n->active = true;
}

bool Phenotype::_traverse(NodeP node) {
	if (!IS_INPUT(node) && node->inputs.empty()) { node->visited = true; return node->active = false; }
	if (IS_INPUT(node)) { node->visited = true; return node->active = true; }
	int ok = 1;
	FOR(i, 0, node->inputs.size()) if (!_traverse(node->inputs[i])) { ok = 0; goto out; }
out:
	node->active = ok;
	node->visited = true;
	return node->active;
}

bool Phenotype::is_traversable() {
	vector<bool> st;
	for (auto& o : outputs) st.PB(_traverse(o));
	return find(ALL(st), false) == st.end();
}

void Phenotype::update_inputs(const VV& in) {
	FOR(k, 0, in.size()) {
		if (k >= SZ(inputs)) throw IndexError("list index out of range");
		if (!any_ne(inputs[k]->value, in[k])) continue;
		reset_eval_statuses();
		inputs[k]->value = in[k];
		inputs[k]->evaluate();
	}
}

void Phenotype::reset_eval_statuses(NodeP from_node) {
	if (from_node && IS_OUTPUT(from_node)) return;
	if (from_node && IS_FUNC(from_node)) {
		long c = 0;
		try { c = get_node_column(from_node); } catch (ValueError&) { goto all; }
		from_node->evaluated = false;
		for (auto& n : vec_slice(pool, config->pool_shape[0] * (c + 1))) n->evaluated = false;
		return;
	}
all:
	for (auto& n : pool) n->evaluated = false;
	for (auto& n : outputs) n->evaluated = false;
}

VV Phenotype::evaluate() { VV r; for (auto& o : outputs) r.PB(o->inputs[0]->evaluate()); return r; }

PhenoP Phenotype::clone() {
	map<Node*, NodeP> memo;
	PhenoP p = make_shared<Phenotype>();
	for (auto& n : inputs) p->inputs.PB(deepcopy(n, memo));
	for (auto& n : outputs) p->outputs.PB(deepcopy(n, memo));
	for (auto& n : pool) p->pool.PB(deepcopy(n, memo));
	if (config) p->config = (p->own_config = make_shared<Config>(*config)).get();
	return p;
}

void Phenotype::random_init() {
	int nr = config->pool_shape[0], nc = config->pool_shape[1];
	if (!nr) throw ValueError("range() arg 3 must not be zero");
	inputs.clear();
	FOR(k, 0, config->input_size) inputs.PB(InputNode({Value(0)}));
	pool.clear();
	FOR(j, 0, nr * nc) pool.PB(FunctionNode({}, rng_choice(config->function_table)));
	for (int ni = 0; ni < nr * nc; ni += nr) {
		VN ok, tmp = concat(get_levelback_nodes((long)ni, config->level_back), inputs);
		for (auto& x : tmp) if (x->active) ok.PB(x);
		FOR(k, 0, nr) {
			NodeP& n = pool[k + ni];
			if (rng_random() < config->initialization_prob) {
				int ar = get_function_arity(n->function);
				if (ar == -1) ar = rng_randint(0, min(SZ(ok) / 2, 4) + 1);
				while (ar-- > 0) n->inputs.PB(rng_choice(ok));
				n->active = true;
			} else n->active = false;
		}
	}
	outputs.clear();
	VN ok;
	for (auto& x : concat(vec_slice(pool, -config->level_back * nr), inputs)) if (x->active) ok.PB(x);
	FOR(i, 0, config->output_size) outputs.PB(OutputNode({rng_choice(ok)}));
	refresh_node_states();
}

Evolution::Evolution(Config* config, bool init_population, VP population) : population(population), config(config), init_population(init_population) {
	if (this->init_population) initialize_population();
	if (!this->config->metric) throw ValueError("Metric is not defined (is None).Define metric function and run again.");
	if (!this->config->select_criterion) {
		this->config->select_criterion = [](Phenotype*, VP&) { return false; };
		LOG(30, "The select_criterion function is not defined.Use always `False` function. Define select_criterionand start the evolution again.");
	}
	if (!this->config->stop_criterion) {
		this->config->stop_criterion = [](Phenotype*) { return true; };
		LOG(30, "The stop_criterion function is not defined.Use always `True` function. Define stop_criterion and start the evolution again.");
	}
}

PhenoP Evolution::get_random_phenotype() { PhenoP p = make_shared<Phenotype>(config); p->random_init(); return p; }
void Evolution::initialize_population() { FOR(i, 0, config->max_population_size) population.PB(get_random_phenotype()); }

#define RECONNECT(from, to, half) \
	for (auto& n : concat(half, from->outputs)) FOR(k, 0, n->inputs.size()) { \
		if (IS_FUNC(n->inputs[k])) { long ix = index_of(from->pool, n->inputs[k]); if (ix < cutoff) n->inputs[k] = (*to)[ix]; } \
		else if (IS_INPUT(n->inputs[k])) n->inputs[k] = to->inputs[index_of(from->inputs, n->inputs[k])]; \
	}

VP Evolution::crossover(PhenoP g1, PhenoP g2, int cutoff) {
	if (config->pool_shape[1] == 1) { LOG(30, "Couldn't perform crossover operation over pool of shape (" << shape_str(config->pool_shape) << ")."); return {g1, g2}; }
	if (!cutoff) cutoff = rng_randint(0, config->pool_shape[1] - 1) * config->pool_shape[0];
	PhenoP _g1 = g1->clone(), _g2 = g2->clone();
	VN h11 = vec_slice(_g1->pool, 0, cutoff), h22 = vec_slice(_g2->pool, cutoff);
	RECONNECT(_g2, _g1, h22)
	VN h12 = vec_slice(_g1->pool, cutoff), h21 = vec_slice(_g2->pool, 0, cutoff);
	RECONNECT(_g1, _g2, h12)
	PhenoP m1 = g1->clone(), m2 = g2->clone();
	m1->inputs = _g1->inputs; m1->pool = concat(h11, h22); m1->outputs = _g2->outputs;
	m2->inputs = _g2->inputs; m2->pool = concat(h21, h12); m2->outputs = _g1->outputs;
	m1->refresh_node_states();
	m2->refresh_node_states();
	VP r;
	if (m1->is_traversable()) r.PB(m1);
	if (m2->is_traversable()) r.PB(m2);
	return r;
}

VP Evolution::select() {
	VP sel;
	for (auto& p : population) {
		bool ok = false;
		try { ok = config->select_criterion(p.get(), population); }
		catch (exception& e) { LOG(40, "Exception raised when executing `select` method: " << e.what()); ok = false; }
		if (ok) sel.PB(p);
	}
	return sel;
}

bool Evolution::stop_condition() {
	for (auto& p : population) {
		try { if (config->stop_criterion(p.get())) return true; }
		catch (exception& e) { LOG(40, "Exception raised when cheking `stop_condition`: " << e.what()); }
	}
	return false;
}

int Evolution::extend_if_novel(const VP& ext) { int c = 0; for (auto& p : ext) c += append_if_novel(p); return c; }

bool Evolution::append_if_novel(PhenoP p) {
	if (history.count(config->novelty_function(p.get()))) return false;
	population.PB(p);
	return true;
}

void Evolution::append_to_history(const VP& ps) { for (auto& p : ps) history.insert(config->novelty_function(p.get())); }

void Evolution::rectify_population() {
	vector<double> ms, vals;
	VP sel, res;
	for (auto& p : population) {
		try { ms.PB(config->metric(p.get())); sel.PB(p); }
		catch (exception& e) { LOG(40, "Exception raised: " << e.what()); }
	}
	for (double m : ms) if (find(ALL(vals), m) == vals.end()) vals.PB(m);
	for (double v : vals) {
		VP c;
		FOR(i, 0, sel.size()) if (ms[i] == v) c.PB(sel[i]);
		if (c.size() > 2) res.PB(rng_choice(c)); else extend(res, c);
	}
	population = res;
	int cnt = 0;
	while (SZ(population) < config->max_population_size) {
		append_if_novel(get_random_phenotype());
		if (++cnt % 1000 == 0) LOG(20, "Searching for novel phenotypes. # of iterations: " << cnt << ".");
	}
}

pair<PhenoP, double> Evolution::run(int nmax) {
	nmax = min(nmax, config->max_iterations);
	for (int n = 0; n < nmax && !stop_condition(); n++) {
		VP sel = select(), kids;
		int s = sel.size();
		while (s < config->max_population_size) {
			if (rng_random() < config->crossover_prob && sel.size() >= 2) {
				VP ab = rng_sample(sel, 2), x = crossover(ab[0], ab[1]);
				s += x.size();
				extend(kids, x);
				continue;
			}
			PhenoP kid = rng_choice(population)->clone();
			kid->mutate();
			kids.PB(kid);
			s++;
		}
		double best = get_best_solution().second;
		VP h;
		for (auto& p : population) if (!contains(sel, p) && config->metric(p.get()) > best) h.PB(p);
		append_to_history(h);
		population = sel;
		rectify_population();
	}
	return get_best_solution();
}

pair<PhenoP, double> Evolution::get_best_solution() {
	vector<pair<PhenoP, double>> r;
	for (auto& p : population) try { r.PB({p, config->metric(p.get())}); } catch (ZeroDivisionError&) {}
	if (r.empty()) throw ValueError("min() iterable argument is empty");
	auto b = r[0];
	FOR(i, 1, r.size()) if (r[i].second < b.second) b = r[i];
	return b;
}
