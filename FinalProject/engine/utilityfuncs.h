#pragma once
#include <string>
#include <cmath>
using namespace std;

bool isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isCharacter(char c) { return isLetter(c) || isDigit(c); }

char toLowercase(char c) {
	if (c <= 'A' || c >= 'Z') return c;
	return c + 32;
}

string toLowercase(const string& s) {
    string r = s;
    for (int i = 0; i < r.size(); i++)
		r[i] = toLowercase(r[i]);
    return r;
}

int getMax(int a, int b) { return a > b ? a : b; }

int nearestwhole(long numerator, long denonimator) {
	if (denonimator <= 0) return 0;
	return round((numerator * 100.0) / denonimator);
}

bool integerr(const string& s, int& out) {
	if (s.empty()) return false;
	out = 0;
	for (int i = 0; i < s.size(); i++) {
		if (!isDigit(s[i])) return false;
		out = out * 10 + (s[i] - '0');
	}
	return true;
}

struct LogFuncs {
	bool& quiet;

	void printt(const string& s) { if (!quiet) cout << s; }

	void print_wline(const string& s) { if (!quiet) cout << s << "\n"; }

	void printerr(const string& s) { print_wline("\033[38;5;204merror: " + s+ "\033[0m"); }

	void usage(const string& s) { printerr("\033[38;5;219musage: " + s+ "\033[0m"); }

	string stringifynum(long v) { return to_string(v); }

	string plural(long n, const char* w) { return to_string(n) + " " + w + (n == 1 ? "" : "s"); }

	string lid(unsigned long long v) { return "L" + to_string(v); }

	string cid(unsigned int v) { return "c" + to_string(v); }

	LogFuncs(bool& quiet): quiet(quiet){}
};