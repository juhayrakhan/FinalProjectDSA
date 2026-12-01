#pragma once
#include <iostream>
#include <fstream>
#include "../basic structures/all.h"
#include "../tracker.h"
#include "tokenisehelp.h"

using namespace std;

const int OP_INS = 0, OP_DEL = 1, OP_EDIT = 2;

// One operation. InsertLine: id=new line, anchor=line above, newText, currentauthor.
// DeleteLine: id, anchor=prevLineID, oldText, originalauthor (currentauthor = who deleted, for the log).
// EditLine: id, oldText, newText, originalauthor, currentauthor.
struct Operation {
	int type;
	unsigned long long id, anchor;
	std::string oldText, newText;
	std::string originalauthor, currentauthor;
	Operation() : type(0), id(0), anchor(0) {}
};

struct CommitNode {
	unsigned int num;
	CommitNode* p1, * p2;
	int tick, depth;
	CircularQueue<Operation> ops;
	Bloom* bloom;
	int refs;                 // child commits + document heads
	int markA, markB, chk;    // traversal stamps / checker scratch
	CommitNode() : num(0), p1(0), p2(0), tick(0), depth(0), bloom(0), refs(0), markA(0), markB(0), chk(0) {}
	~CommitNode() { NoArgument<Bloom>::deallocate(bloom); }
};

struct Doc;

struct FileNode {                // explorer (N-ary tree) node
	std::string name, path;
	bool file, starred;
	FileNode* parent;
	DynamicArray<FileNode*> child;
	Doc* doc;
	FileNode() : file(false), starred(false), parent(0), doc(0) {}
};

struct Edge { unsigned int other; int count; };
struct Unres { std::string path; int count; };

struct Doc {
	unsigned int id; FileNode* node;
	LineTree tree;            // working text
	CircularQueue<Operation> staged;
	CommitNode* head;
	int lastMod;
	bool inBin;
	DynamicArray<Edge> out[2], in[2];     // [0] links, [1] embeds
	DynamicArray<Unres> unres[2];
	int visit; Doc* par; bool expanding;
	Doc() : id(0), node(0), head(0), lastMod(0), inBin(false), visit(0), par(0), expanding(false) {}
};

struct BinItem { int num; FileNode* node; std::string origParent; std::string origName; };
struct Delta { int k; std::string path; int d; };

// kind 1 = edited, 2 = deleted on the target
struct Touch { int kind; unsigned long long prev; };

class Input {
public: // source of command lines (keyboard, script, fuzzer answers)
	virtual bool line(std::string& out) = 0;
	virtual bool isScript() = 0;
	virtual ~Input() {}
};
class TerminalInput : public Input {
public:
	bool line(std::string& out) {
		if (!getline(cin, out)) return false;
		if (!out.empty() && out[out.size() - 1] == '\r') out.erase(out.size() - 1);
		return true;
	}
	bool isScript() { return false; }
};
class FileInput : public Input {
public:
	ifstream f; bool ok;
	FileInput(const std::string& path) : f(path.c_str()) { ok = f.is_open(); }
	bool line(std::string& out) {
		if (!getline(f, out)) return false;
		if (!out.empty() && out[out.size() - 1] == '\r') out.erase(out.size() - 1);
		return true;
	}
	bool isScript() { return true; }
};