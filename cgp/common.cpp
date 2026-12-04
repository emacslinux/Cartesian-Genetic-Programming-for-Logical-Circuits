#include "common.hpp"

#define N 624
#define M 397

static uint32_t mt[N];
static int mti = N + 1;

static void init_genrand(uint32_t s) {
	mt[0] = s;
	for (mti = 1; mti < N; mti++) mt[mti] = 1812433253U * (mt[mti - 1] ^ (mt[mti - 1] >> 30)) + mti;
}

static void init_by_array(const uint32_t* key, size_t len) {
	init_genrand(19650218U);
	size_t i = 1, j = 0, k = N > len ? N : len;
	for (; k; k--) {
		mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1664525U)) + key[j] + (uint32_t)j;
		i++; j++;
		if (i >= N) { mt[0] = mt[N - 1]; i = 1; }
		if (j >= len) j = 0;
	}
	for (k = N - 1; k; k--) {
		mt[i] = (mt[i] ^ ((mt[i - 1] ^ (mt[i - 1] >> 30)) * 1566083941U)) - (uint32_t)i;
		i++;
		if (i >= N) { mt[0] = mt[N - 1]; i = 1; }
	}
	mt[0] = 0x80000000U;
}

void rng_seed(unsigned long long s) {
	uint32_t key[2] = {(uint32_t)(s & 0xffffffffULL), (uint32_t)(s >> 32)};
	init_by_array(key, key[1] ? 2 : 1);
}

void rng_seed() {
	uint32_t key[N];
	random_device rd;
	FOR(i, 0, N) key[i] = rd();
	key[0] ^= (uint32_t)time(NULL);
	key[1] ^= (uint32_t)chrono::high_resolution_clock::now().time_since_epoch().count();
	init_by_array(key, N);
}

uint32_t rng_genrand() {
	uint32_t y;
	if (mti > N) rng_seed();
	if (mti >= N) {
		int kk = 0;
		for (; kk < N - M; kk++) { y = (mt[kk] & 0x80000000U) | (mt[kk + 1] & 0x7fffffffU); mt[kk] = mt[kk + M] ^ (y >> 1) ^ ((y & 1U) ? 0x9908b0dfU : 0U); }
		for (; kk < N - 1; kk++) { y = (mt[kk] & 0x80000000U) | (mt[kk + 1] & 0x7fffffffU); mt[kk] = mt[kk + (M - N)] ^ (y >> 1) ^ ((y & 1U) ? 0x9908b0dfU : 0U); }
		y = (mt[N - 1] & 0x80000000U) | (mt[0] & 0x7fffffffU);
		mt[N - 1] = mt[M - 1] ^ (y >> 1) ^ ((y & 1U) ? 0x9908b0dfU : 0U);
		mti = 0;
	}
	y = mt[mti++];
	y ^= (y >> 11); y ^= (y << 7) & 0x9d2c5680U; y ^= (y << 15) & 0xefc60000U; y ^= (y >> 18);
	return y;
}

double rng_random() { uint32_t a = rng_genrand() >> 5, b = rng_genrand() >> 6; return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0); }

long rng_randbelow(long n) {
	if (n <= 0) return 0;
	int k = 0;
	for (long t = n; t; t >>= 1) k++;
	long r;
	do r = rng_genrand() >> (32 - k); while (r >= n);
	return r;
}

long rng_randint(long a, long b) {
	if (b < a) throw ValueError("empty range in randrange(" + to_string(a) + ", " + to_string(b + 1) + ")");
	return a + rng_randbelow(b - a + 1);
}

bool any_ne(const Value& a, const Value& b) {
	if (a.size() != b.size() && a.size() != 1 && b.size() != 1) return true;
	FOR(i, 0, a.size() == 1 ? b.size() : a.size()) if (a[a.size() == 1 ? 0 : i] != b[b.size() == 1 ? 0 : i]) return true;
	return false;
}

string num_str(double x) {
	if (x != x) return "nan";
	if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
	char buf[64];
	int p = 0;
again:
	snprintf(buf, sizeof buf, "%.*e", p, x);
	if (strtod(buf, NULL) != x && ++p < 17) goto again;
	string s = buf, m = s.substr(0, s.find('e')), d, out;
	int e = atoi(s.c_str() + s.find('e') + 1);
	for (char c : m) if (isdigit(c)) d += c;
	if (e >= -4 && e < 16) {
		if (e < 0) out = "0." + string(-e - 1, '0') + d;
		else if (SZ(d) <= e + 1) out = d + string(e + 1 - d.size(), '0') + ".0";
		else out = d.substr(0, e + 1) + "." + d.substr(e + 1);
	} else {
		out = d.substr(0, 1);
		if (d.size() > 1) out += "." + d.substr(1);
		char eb[16];
		snprintf(eb, sizeof eb, "e%c%02d", e < 0 ? '-' : '+', e < 0 ? -e : e);
		out += eb;
	}
	return (m[0] == '-' ? "-" : "") + out;
}

string value_str(const Value& v) {
	if (SZ(v) == 1) {
		if (v.isint) { char b[32]; snprintf(b, sizeof b, "%.0f", v[0]); return b; }
		return num_str(v[0]);
	}
	vector<string> ip, fp;
	size_t L = 0, R = 0;
	for (double x : v) {
		char b[400];
		snprintf(b, sizeof b, "%.8f", x);
		string s = b;
		size_t d = s.find('.');
		if (d == string::npos) { ip.PB(s); fp.PB(""); }
		else { while (s.back() == '0') s.pop_back(); ip.PB(s.substr(0, d)); fp.PB(s.substr(d + 1)); }
		L = max(L, ip.back().size()); R = max(R, fp.back().size());
	}
	string out, line = " ";
	FOR(i, 0, v.size()) {
		string w = string(L - ip[i].size(), ' ') + ip[i] + (std::isfinite(v[i]) ? "." : " ") + fp[i] + string(R - fp[i].size(), ' ');
		if (line.size() + w.size() > 74 && line.size() > 1) { while (line.back() == ' ') line.pop_back(); out += line + "\n"; line = " "; }
		line += w;
		if (i + 1 < SZ(v)) line += " ";
	}
	return "[" + (out + line).substr(1) + "]";
}

double percentile(vector<double> a, double q) {
	for (double x : a) if (x != x) return NAN;
	sort(ALL(a));
	long n = a.size();
	double vi = (n - 1) * (q / 100.0);
	long lo = (long)floor(vi), hi = lo + 1;
	if (vi >= n - 1) lo = hi = n - 1;
	if (vi < 0) lo = hi = 0;
	double g = vi - floor(vi), d = a[hi] - a[lo];
	return g >= 0.5 ? a[hi] - d * (1 - g) : a[lo] + d * g;
}

int log_level = 30;
vector<string> log_targets;
bool log_ready = false;

bool log_enabled(int level) { return level >= log_level; }

void log_write(int level, const string& msg) {
	if (!log_ready) { cerr << msg << endl; return; }
	static const char* names[] = {"NOTSET", "DEBUG", "INFO", "WARNING", "ERROR", "CRITICAL"};
	auto now = chrono::system_clock::now();
	time_t t = chrono::system_clock::to_time_t(now);
	char ts[64], line[128];
	strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", localtime(&t));
	snprintf(line, sizeof line, "%s,%03ld - %s - ", ts, (long)(chrono::duration_cast<chrono::milliseconds>(now.time_since_epoch()).count() % 1000), names[min(max(level / 10, 0), 5)]);
	for (auto& tgt : log_targets) if (tgt == "") cout << line << msg << endl; else { ofstream f(tgt.c_str(), ios::app); f << line << msg << endl; }
}
