#pragma once
#include <string>
#include <cmath>
using namespace std;

inline bool isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }
inline bool isCharacter(char c) { return isLetter(c) || isDigit(c); }

inline char toLowercase(char c) {
	if (c < 'A' || c > 'Z') return c;
	return c + 32;
}

inline string toLowercase(const string& s) {
    string r = s;
    for (int i = 0; i < r.size(); i++)
		r[i] = toLowercase(r[i]);
    return r;
}

inline int getMax(int a, int b) { return a > b ? a : b; }

inline int nearestperc(long numerator, long denonimator) {
	if (denonimator <= 0) return 0;
	return round((numerator * 100.0) / denonimator);
}

inline bool integerr(const string& s, int& ret) {
	if (s.empty()) return false;
	ret = 0;
	for (int i = 0; i < s.size(); i++) {
		if (!isDigit(s[i])) return false;
		ret = ret * 10 + (s[i] - '0');
	}
	return true;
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

	LogFuncs(bool& quiet): quiet(quiet){}
};