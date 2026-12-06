#pragma once
#include "../basic structures/dynamicarray.h"
#include <string>
using namespace std;

/// complete 

inline void cleanstring(const string& s, DynamicArray<string>& ret) {
	ret.clear();
	int count = static_cast<int>(s.size());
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
	int n = static_cast<int>(s.size());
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

inline string getextension(const string& n) {
	int k = static_cast<int>(n.rfind('.'));
	return k < 0 ? string("") : n.substr(k + 1);
}

inline long docsize(Doc* d) {
	long s = 0;
	for (AvlNode* x = d->tree.first(); x; x = AVLTree::next(x))
		s += static_cast<int>(x->text.size()) + 1;
	return s;
}

inline long getfilesize(FileNode* f, int key) {
	return key == 1 ? (long)f->doc->lastMod : docsize(f->doc);
}

inline int comparesizes(FileNode* a, FileNode* b, int key) {
	if (key == 0 || key == 3) {
		string x = lower(key == 0 ? a->name : getextension(a->name)), y = lower(key == 0 ? b->name : getextension(b->name));
		return x < y ? -1 : (y < x ? 1 : 0);
	}
	long x = getfilesize(a, key), y = getfilesize(b, key);
	return x < y ? -1 : (y < x ? 1 : 0);
}

inline bool validDir(const string& t) {
	if (t.empty()) return false;
	if (t[0] != '/') return validName(t);
	int i = 1;
	if (i >= t.size()) return false;
	while (i <= t.size()) {
		int j = static_cast<int>(t.find('/', i));
		if (j < 0) j = static_cast<int>(t.size());
		if (!validName(t.substr(i, j - i))) return false;
		i = j + 1;
	}
	return true;
}

inline void scandirectory(const string& text, int kind, DynamicArray<string>& out) {
	string op = kind ? "{{embed:" : "[[", cl = kind ? "}}" : "]]";
	int i = 0;
	for (;;) {
		int a = static_cast<int>(text.find(op, i));
		if (a < 0) break;
		int s = a + static_cast<int>(op.size());
		int e = static_cast<int>(text.find(cl, s));
		if (e < 0) break;
		string t = text.substr(s, e - s);
		if (validDir(t)) { out.push(t); i = e + 2; }
		else i = a + 1;
	}
}

inline string restoredName(const string& name) {
	int dot = (int)name.rfind('.');
	if (dot < 0) return name + "_restored";
	return name.substr(0, dot) + "_restored" + name.substr(dot);
}

inline string fileLine(FileNode* f) {
	bool a; LogFuncs LF(a);
	string ret = "";
	ret += (f->starred ? "* " : "");
	ret += f->name + " " + LF.plural(f->doc->tree.size(), "line");
	ret += " " + LF.stringifynum(docsize(f->doc)) + " B t=" + LF.stringifynum(f->doc->lastMod);
	return ret;
}
