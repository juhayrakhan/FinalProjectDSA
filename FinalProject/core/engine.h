// engine.h - the PaperTrail engine: model types and the Engine class.
// The Engine's member functions live in the part_*.h files, which are included
// INSIDE the class body (so every function sees every other one).
#pragma once
#include <iostream>
#include <fstream>
#include "../basic structures/all.h"
#include "tokenisehelp.h"

using namespace std;

const int OP_INS = 0, OP_DEL = 1, OP_EDIT = 2;

// One operation. InsertLine: id=new line, anchor=line above, newText, currentauthor.
// DeleteLine: id, anchor=prevLineID, oldText, originalauthor (currentauthor = who deleted, for the log).
// EditLine: id, oldText, newText, originalauthor, currentauthor.
struct Operation {
	int type;
	unsigned long long id, anchor;
	string oldText, newText;
	string originalauthor, currentauthor;
	Operation(): type(0), id(0), anchor(0) {}
};

struct CommitNode {
	unsigned int num;
	CommitNode *p1, *p2;
	int tick, depth;
	CircularQueue<Operation> ops;
	Bloom* bloom;
	int refs;                 // child commits + document heads
	int markA, markB, chk;    // traversal stamps / checker scratch
	CommitNode(): num(0), p1(0), p2(0), tick(0), depth(0), bloom(0), refs(0), markA(0), markB(0), chk(0) {}
	~CommitNode() { delete bloom; }
};

struct Doc;

struct FileNode {                // explorer (N-ary tree) node
	string name, path;
	bool file, starred;
	FileNode* parent;
	DynamicArray<FileNode*> child;
	Doc* doc;
	FileNode() : file(false), starred(false), parent(0), doc(0) {}
};

struct Edge { unsigned int other; int count; };
struct Unres { string path; int count; };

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
	Doc(): id(0), node(0), head(0), lastMod(0), inBin(false), visit(0), par(0), expanding(false) {}
};

struct BinItem { int num; FileNode* node; string origParent; string origName; };
struct Delta { int k; string path; int d; };

// kind 1 = edited, 2 = deleted on the target
struct Touch { int kind; unsigned long long prev; };

class Input {
public: // source of command lines (keyboard, script, fuzzer answers)
	virtual bool line(string& out) = 0;
	virtual bool isScript() = 0;
	virtual ~Input() {}
};
class TerminalInput: public Input {
public:
	bool line(string& out) {
		if (!getline(cin, out)) return false;
		if (!out.empty() && out[out.size() - 1] == '\r') out.erase(out.size() - 1);
		return true;
	}
	bool isScript() { return false; }
};
class FileInput: public Input {
public:
	ifstream f; bool ok;
	FileInput(const string& path) : f(path.c_str()) { ok = f.is_open(); }
	bool line(string& out) {
		if (!getline(f, out)) return false;
		if (!out.empty() && out[out.size() - 1] == '\r') out.erase(out.size() - 1);
		return true;
	}
	bool isScript() { return true; }
};

class Engine {
public:
	int bpOrder; bool quiet;
	int tick; unsigned long long nextLine; unsigned int nextFile, nextCommit;
	int binCtr, stampCtr, visitCtr;
	FileNode* root; FileNode* cwd; Doc* cur;
	HashMap<string, FileNode*, HStr> paths;          // absolute path -> node (live nodes only)
	HashMap<unsigned long long, Doc*, HId> docById;           // FileID -> document
	HashMap<unsigned long long, CommitNode*, HId> commits;        // CommitID -> commit
	DynamicArray<Doc*> docs;                          // every document not yet permanently deleted, FileID order
	DynamicArray<BinItem*> bin;
	BPlus index;
	CountingBloom bl;
	HashMap<string, char, HStr> blocked;          // exact set behind the counting filter
	long avoided;
	Input* in; bool script, checkOn, halted, exiting;
	long checkCount; unsigned int bloomM, bloomK;

	Engine(int order, bool q)
		: bpOrder(order), quiet(q), tick(0), nextLine(0), nextFile(0), nextCommit(0),
		  binCtr(0), stampCtr(0), visitCtr(0), root(0), cwd(0), cur(0),
		  index(order), bl(1024, 3), avoided(0), in(0), script(false), checkOn(false),
		  halted(false), exiting(false), checkCount(0), bloomM(32768), bloomK(3) {
		root = new FileNode;
		root->path = "/";
		cwd = root;
		paths.put("/", root);
	}
	~Engine() {
		for (int i = 0; i < docs.size(); i++) delete docs[i];
		for (int i = 0; i < commits.nb; i++)
			for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next)
				delete x->val;
		for (int i = 0; i < bin.size(); i++) { freeFN(bin[i]->node); delete bin[i]; }
		freeFN(root);
	}

#include "part_core.h"
#include "part_explorer.h"
#include "part_doc.h"
#include "part_history.h"
#include "part_search.h"
#include "part_tools.h"
};
