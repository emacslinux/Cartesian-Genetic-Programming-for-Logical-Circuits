#ifndef COMMON_HPP
#define COMMON_HPP

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
using namespace std;

#define FOR(i, a, b) for (int i = (a); i < (int)(b); i++)
#define ALL(v) (v).begin(), (v).end()
#define SZ(v) ((int)(v).size())
#define PB push_back
typedef long long ll;

#define CGP_PI 3.141592653589793
#define LOG_DEBUG 10
#define LOG_INFO 20
#define LOG_WARNING 30
#define LOG_ERROR 40

struct CgpException : runtime_error { CgpException(const string& m) : runtime_error(m) {} };
struct ValueError : CgpException { ValueError(const string& m) : CgpException(m) {} };
struct TypeError : CgpException { TypeError(const string& m) : CgpException(m) {} };
struct IndexError : CgpException { IndexError(const string& m) : CgpException(m) {} };
struct ZeroDivisionError : CgpException { ZeroDivisionError(const string& m) : CgpException(m) {} };

struct Value : vector<double> {
	bool isint;
	Value() : isint(false) {}
	Value(int x) : vector<double>(1, x), isint(true) {}
	Value(double x) : vector<double>(1, x), isint(false) {}
	Value(initializer_list<double> l) : vector<double>(l), isint(false) {}
	Value(const vector<double>& v) : vector<double>(v), isint(false) {}
};

#define VALUE_OP(OP, KEEPINT) \
inline Value operator OP(const Value& a, const Value& b) { \
	if (a.size() != b.size() && a.size() != 1 && b.size() != 1) throw ValueError("operands could not be broadcast together"); \
	Value r; r.resize(a.size() == 1 ? b.size() : a.size()); \
	FOR(i, 0, r.size()) r[i] = a[a.size() == 1 ? 0 : i] OP b[b.size() == 1 ? 0 : i]; \
	r.isint = KEEPINT && a.isint && b.isint; \
	if (r.isint) for (auto& x : r) if (x == 0) x = 0; \
	return r; \
}
VALUE_OP(+, true)
VALUE_OP(-, true)
VALUE_OP(*, true)
VALUE_OP(/, false)

inline Value abs(const Value& a) { Value r = a; for (auto& x : r) x = std::fabs(x); return r; }
inline Value sqrt(const Value& a) { Value r = a; r.isint = false; for (auto& x : r) x = std::sqrt(x); return r; }
bool any_ne(const Value& a, const Value& b);
string num_str(double x);
string value_str(const Value& v);
double percentile(vector<double> a, double q);

void rng_seed(unsigned long long s);
void rng_seed();
uint32_t rng_genrand();
double rng_random();
long rng_randbelow(long n);
long rng_randint(long a, long b);

template<class T> T rng_choice(const vector<T>& seq) {
	if (!seq.size()) throw IndexError("Cannot choose from an empty sequence");
	return seq[rng_randbelow(seq.size())];
}

template<class T> vector<T> rng_sample(const vector<T>& v, long k) {
	long n = v.size();
	if (k < 0 || k > n) throw ValueError("Sample larger than population or is negative");
	vector<T> res(k);
	long s = 21;
	if (k > 5) { long p = 1, e = (long)ceil(log((double)(k * 3)) / log(4.0)); while (e-- > 0) p *= 4; s += p; }
	if (n <= s) {
		vector<T> tmp(v);
		for (long i = 0; i < k; i++) { long j = rng_randbelow(n - i); res[i] = tmp[j]; tmp[j] = tmp[n - i - 1]; }
		return res;
	}
	set<long> used;
	for (long i = 0; i < k; i++) {
		long j;
		do j = rng_randbelow(n); while (used.count(j));
		used.insert(j);
		res[i] = v[j];
	}
	return res;
}

template<class T> void rng_shuffle(vector<T>& x) { for (long i = SZ(x) - 1; i >= 1; i--) swap(x[i], x[rng_randbelow(i + 1)]); }

template<class T> vector<T> vec_slice(const vector<T>& v, long a, long b = LONG_MAX) {
	long n = v.size();
	if (a < 0) a = max(a + n, 0L); else if (a > n) a = n;
	if (b < 0) b = max(b + n, 0L); else if (b > n) b = n;
	if (b < a) b = a;
	return vector<T>(v.begin() + a, v.begin() + b);
}

template<class T> long index_of(const vector<T>& v, const T& x) {
	FOR(i, 0, v.size()) if (v[i] == x) return i;
	throw ValueError("x not in list");
}

template<class T> bool contains(const vector<T>& v, const T& x) { return find(ALL(v), x) != v.end(); }
template<class T> void extend(vector<T>& a, const vector<T>& b) { a.insert(a.end(), ALL(b)); }
template<class T> vector<T> concat(vector<T> a, const vector<T>& b) { extend(a, b); return a; }

extern int log_level;
extern vector<string> log_targets;
extern bool log_ready;
bool log_enabled(int level);
void log_write(int level, const string& msg);
#define LOG(lvl, msg) do { if (log_enabled(lvl)) { ostringstream _s; _s << msg; log_write(lvl, _s.str()); } } while (0)
#define ULOG(lvl, msg) do { if ((lvl) >= LOG_WARNING) { ostringstream _s; _s << msg; cerr << _s.str() << endl; } } while (0)

#endif
