#pragma once
#include "../basic structures/dynamicarray.h"
#include <string>
using namespace std;

// ---------------------------------------------------------------- Text helpers
// token: maximal run of English letters/digits, lowercased (Section 2)
inline void tokenize(const string& s, DynamicArray<string>& out) {
	out.clear();
	int i = 0, count = s.size();
	while (i < count) {
		if (isCharacter(s[i])) {
			string x;
			while (i < count && isCharacter(s[i])) { x += toLowercase(s[i]); i++; }
			out.push(x);
		}
		else i++;
	}
}

inline bool hasTok(DynamicArray<string>& a, const string& x) {
	for (int i = 0; i < a.size(); i++) if (a[i] == x) return true;
	return false;
}

inline void distinctTok(const string& s, DynamicArray<string>& out) {
	DynamicArray<string> all;
	tokenize(s, all);
	out.clear();
	for (int i = 0; i < all.size(); i++) if (!hasTok(out, all[i])) out.push(all[i]);
}

inline void split(const string& s, DynamicArray<string>& t, string& tail) {
	int i = 0, n = s.size();
	while (i < n) {
		while (i < n && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r')) i++;
		if (i >= n) break;
		if (s[i] == '"') {
			tail = s.substr(i);
			while (!tail.empty() && (tail[tail.size() - 1] == ' ' || tail[tail.size() - 1] == '\t')) tail.erase(tail.size() - 1);
			return;
		}
		int j = i;
		while (j < n && s[j] != ' ' && s[j] != '\t' && s[j] != '\r') j++;
		t.push(s.substr(i, j - i));
		i = j;
	}
}