#include "plotter.hpp"

static vector<Node*> order;
static map<Node*, map<string, string>> attrs;
static map<Node*, vector<pair<Node*, string>>> adj;
static set<Node*> written;
static ostringstream out;

static string dot_quote(const string& s) {
	string r = "\"";
	for (char c : s) r += c == '"' ? "\\\"" : c == '\n' ? "\\n" : string(1, c);
	return r + "\"";
}

static void add_node(Node* n, map<string, string> a) {
	if (!attrs.count(n)) { order.PB(n); attrs[n]; }
	for (auto& kv : a) attrs[n][kv.first] = kv.second;
}

static void add_edge(Node* u, Node* v, string lbl) {
	add_node(u, {});
	add_node(v, {});
	for (auto& e : adj[u]) if (e.first == v) { if (lbl.size()) e.second = lbl; return; }
	adj[u].PB({v, lbl});
}

static void write_node(Node* n) {
	written.insert(n);
	out << "\t" << (uintptr_t)n;
	if (attrs[n].size()) {
		out << "\t[";
		int first = 1;
		for (auto& kv : attrs[n]) { out << (first ? "" : ",\n\t\t") << kv.first << "=" << dot_quote(kv.second); first = 0; }
		out << "]";
	}
	out << ";\n";
}

string CGPPlotter::grid_plot(PhenoP ph, string fname, bool active_only) {
	order.clear(); attrs.clear(); adj.clear(); written.clear(); out.str(""); out.clear();
	if (fname.size()) { ULOG(20, "Setting filename: " << fname << "."); filename = fname; }
	ph->refresh_node_states();
	FOR(i, 0, ph->inputs.size()) {
		Node* n = ph->inputs[i].get();
		ULOG(20, "Including input node, id: " << (uintptr_t)n << ".");
		add_node(n, {{"pos", to_string(0) + "," + to_string(i) + "!"}, {"shape", "square"}, {"label", "in[" + to_string(i + 1) + "]\n(" + value_str(n->value) + ")"}});
	}
	FOR(i, 0, ph->pool.size()) {
		Node* n = ph->pool[i].get();
		if (active_only && !n->active) { ULOG(20, "Excluding non-active functional node, id: " << (uintptr_t)n << "."); continue; }
		string col = n->active ? active_color : passive_color;
		// "stype" is the original's typo, so the circles stay unfilled like in the python's pdfs
		add_node(n, {{"stype", "filled"}, {"shape", "circle"}, {"label", "[" + to_string(ph->get_node_row((long)i) + 1) + ", " + to_string(ph->get_node_column((long)i) + 1) + "]\n" + n->short_repr()}, {"fillcolor", col}, {"color", col}});
		ULOG(20, "Including functional node, id: " << (uintptr_t)n << ".");
	}
	FOR(i, 0, ph->outputs.size()) {
		Node* n = ph->outputs[i].get();
		add_node(n, {{"shape", "square"}, {"label", "out[" + to_string(i) + "]"}});
		ULOG(20, "Including output node, id: " << (uintptr_t)n << ".");
	}
	for (auto& n2 : concat(ph->pool, ph->outputs)) FOR(i, 0, n2->inputs.size()) {
		NodeP n1 = n2->inputs[i];
		if (active_only && (!n1->active || !n2->active)) continue;
		add_edge(n1.get(), n2.get(), n2->kind == ph->pool[0]->kind ? "x" + to_string(i + 1) : "");
		ULOG(20, "Inserting edge between node1(" << (uintptr_t)n1.get() << ") and node2(" << (uintptr_t)n2.get() << ").");
	}

	out << "strict digraph \"\" {\n\tgraph [overlap=False,\n\t\tsplines=True\n\t];\n\tnode [label=\"\\N\"];\n";
	for (Node* n : order) {
		if (!written.count(n)) write_node(n);
		for (auto& e : adj[n]) {
			if (!written.count(e.first)) write_node(e.first);
			out << "\t" << (uintptr_t)n << " -> " << (uintptr_t)e.first;
			if (e.second.size()) out << "\t[label=" << e.second << "]";
			out << ";\n";
		}
	}
	out << "}\n";

	string dot = filename + ".dot";
	ofstream f(dot.c_str());
	f << out.str();
	f.close();
	if (system((prog + " -Tpdf \"" + dot + "\" -o \"" + filename + "\"").c_str())) ULOG(40, "Graphviz (" << prog << ") failed or is not installed.");
	else ULOG(20, "Graph created: " << filename << ".");
	remove(dot.c_str());
	return out.str();
}
