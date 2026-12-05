#pragma once
#include "../basic structures/dynamicarray.h"
#include <string>
using namespace std;

/// COMPLETE

inline void cleanstring(const string& s, DynamicArray<string>& ret) {
	ret.clear();
	int count = s.size();
	for (int i = 0; i < count; i++)
		if (isCharacter(s[i])) {
			string x;
			for (; i < count && isCharacter(s[i]);i++)
				x += lower(s[i]);
			ret.push(x);
		}
}

inline bool exists(DynamicArray<string>& a, const string& x) {
	for (int i = 0; i < a.size(); i++)
		if (a[i] == x) return true;
	return false;
}

inline void uniquewords(const string& s, DynamicArray<string>& ret) {
	DynamicArray<string> all;
	cleanstring(s, all);
	ret.clear();
	for (int i = 0; i < all.size(); i++)
		if (!exists(ret, all[i]))
			ret.push(all[i]);
}

inline void getquoted(const string& s, DynamicArray<string>& t, string& quotepart) {
	int n = s.size();
	t.clear(); quotepart.clear();
	for (int i = 0; i < n;) {
		while (i < n && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r'))
			i++;
		if (i >= n) break;

		if (s[i] == '"') {
			quotepart = s.substr(i);
			while (!quotepart.empty() && (quotepart[quotepart.size() - 1] == ' ' || quotepart[quotepart.size() - 1] == '\t'))
				quotepart.erase(quotepart.size() - 1);
			return;
		}

		int j = i;
		while (j < n && s[j] != ' ' && s[j] != '\t' && s[j] != '\r')
			j++;

		t.push(s.substr(i, j - i));
		i = j;
	}
}

inline bool confirmquote(const string& tail, string& out) {
	bool temp = false; LogFuncs LF(temp);
	if (tail.empty() || tail[0] != '"') {
		LF.printerr("text must be inside double quotes");
		return false;
	}
	string r; int i; bool closed = false;
	for (i = 1; i < tail.size(); i++) {
		char c = tail[i];
		if (c == '\\' && i + 1 < tail.size() && tail[i + 1] == '"') {
			r += '"'; i++; continue;
		}
		if (c == '"') {
			closed = true; break;
		}
		r += c;
	}
	if (closed) i++;
	if (!closed || i < tail.size()) {
		LF.printerr("text must be inside double quotes");
		return false;
	}
	if (r.size() > 200) {
		LF.printerr("line text is longer than 200 characters");
		return false;
	}
	out = r;
	return true;
}

inline bool validName(const string& s) {
	if (s.empty() || s.size() > 32) return false;
	for (int i = 0; i < s.size(); i++) {
		char c = s[i];
		if (!(isCharacter(c) || c == '.' || c == '_' || c == '-')) return false;
	}
	return true;
}

inline bool validAuthor(const string& s) {
	if (s.empty() || s.size() > 16) return false;
	for (int i = 0; i < s.size(); i++)
		if (!isCharacter(s[i])) return false;
	return true;
}