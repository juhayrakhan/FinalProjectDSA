#pragma once
#include <iostream>
#include <fstream>
#include "tracker.h"
#include "../basic structures/commitgraph.h"
#include "../basic structures/N_arytree.h"

using namespace std;

struct Doc {
	unsigned int id; FileNode* node;
	AVLTree tree;
	CircularQueue<Operation> staged;
	CommitNode* head;
	int lastMod;
	bool inBin;
	bool expanding;
	Doc() : id(0), node(0), head(0), lastMod(0), inBin(false), expanding(false) {}
};

struct BinItem { int num; FileNode* node; string origParent; string origName; };
struct Delta { int k; string path; int d; };

struct Touch { int kind; unsigned long long prev; };

class Input {
public:
	virtual bool line(string& out) = 0;
	virtual bool isScript() = 0;
};
class TerminalInput : public Input {
public:
	bool line(string& out) {
		if (!getline(cin, out)) return false;
		if (!out.empty() && out[out.size() - 1] == '\r') out.erase(out.size() - 1);
		return true;
	}
	bool isScript() { return false; }
};
class FileInput : public Input {
public:
	ifstream f; bool ok;
	FileInput(const string& path) : f(path.c_str()) {
		ok = f.is_open(); bool x = false;
		LogFuncs f(x);
		if (!ok) f.printerr(path + " not opened.");
	}
	bool line(string& out) {
		if (!getline(f, out)) return false;
		if (!out.empty() && out[out.size() - 1] == '\r') out.erase(out.size() - 1);
		return true;
	}
	bool isScript() { return true; }

};

struct Sh { Doc* d; int n; Bloom* bf; HashMap<string, char, HStr>* set; DynamicArray<string>* list; };