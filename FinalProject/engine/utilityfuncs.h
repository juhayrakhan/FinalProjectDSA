#pragma once
#include <iostream>
#include <string>
#include <cmath>
using namespace std;

// the reason all these funcs have inline
// is because these funcs are being used across all the engine cpps
// and it's causing 1000+ errors isi liye they're inline taake they're
// just copypasted
//

/// complete 

template <class X>
struct maths {
	static X maxx(X a, X b) { return a > b ? a : b; }
	static X powerof(X val, int power) {
		if (power <= 0) return X(1);
		if (power == 1) return val;
		return val * powerof(val, power - 1);
	}
};
inline void pickPair(long x1, long d1, long x2, long d2, long& n, long& d) {
	if (x1 * d2 >= x2 * d1) { n = x1; d = d1; }
	else { n = x2; d = d2; }
}

inline double pickFrac(long x1, long d1, long x2, long d2) {
	long n, d;
	pickPair(x1, d1, x2, d2, n, d);
	return (double)n / (double)d;
}

inline double bloomFalsePositiveRate(int m, int k, int n) {
	return maths<double>::powerof(1.0 - exp(-(double)k * n / m), k) * 100.0;
}

inline bool isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }
inline bool isCharacter(char c) { return isLetter(c) || isDigit(c); }

inline char lower(char c) {
	if (c < 'A' || c > 'Z') return c;
	return c + 32;
}
inline string lower(const string& s) {
	string r = s;
	for (int i = 0; i < (int)r.size(); i++)
		r[i] = lower(r[i]);
	return r;
}

inline string removespace(const string& s) {
	int start = 0;
	while (start < (int)s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r'))
		start++;
	int end = (int)s.size();
	while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r'))
		end--;
	return s.substr(start, end - start);
}

inline bool integerr(const string& s, int& ret) {
	if (s.empty() || s.size() > 9) return false;
	ret = 0;
	for (int i = 0; i < (int)s.size(); i++) {
		if (!isDigit(s[i])) return false;
		ret = ret * 10 + (s[i] - '0');
	}
	return true;
}

inline bool isACommit(const string& s, int& out) {
	return s.size() > 1 && s[0] == 'c' && integerr(s.substr(1), out);
}

inline int nearestperc(long numerator, long denominator) {
	if (denominator <= 0) return 0;
	return (int)round((numerator * 100.0) / denominator);
}

struct LogFuncs {
	bool& quiet;

	void printt(const string& s) { if (!quiet) cout << s; }

	void print_wline(const string& s) { if (!quiet) cout << s << "\n"; }

	void printerr(const string& s) { print_wline("error: " + s); }

	void usage(const string& s) { printerr("usage: " + s); }

	string stringifynum(long v) { return to_string(v); }

	string plural(long n, const char* w) { return to_string(n) + " " + w + (n == 1 ? "" : "s"); }

	string lid(unsigned long long v) { return "L" + to_string(v); }

	string cid(unsigned int v) { return "c" + to_string(v); }

	LogFuncs(bool& quiet) : quiet(quiet) {}
};
