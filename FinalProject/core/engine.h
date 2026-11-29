// engine.h - the PaperTrail engine: model types and the Engine class.
// The Engine's member functions live in the part_*.h files, which are included
// INSIDE the class body (so every function sees every other one).
#pragma once
#include "enginedata.h"
using namespace std;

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


	// core.h
	// part_core.h - (included inside struct Engine) output, parsing, dispatch, run loop.

	void p(const string& s);
	void pl(const string& s);
	void err(const string& s);
	void usage(const string& s);
	static string num(long v);
	static string plural(long n, const char* w);
	static string lid(unsigned long long v);
	static string cid(unsigned int v);

	// ---------------------------------------------------------------- breadcrumb (Section 5.2.2)
	string crumb();

	// ---------------------------------------------------------------- command line parsing
	// words are split on blanks; a word that starts with '"' begins the quoted tail
	void split(const string& s, DynamicArray<string>& t, string& tail);
	// 0 ok, 1 not inside double quotes, 2 longer than 200 characters
	int parseQuoted(const string& tail, string& out);
	bool textArg(const string& tail, string& out);

	// ---------------------------------------------------------------- dispatch
	void exec(const string& line);

	// reads one merge answer line from the active input source
	bool readAnswer(string& a);

	void runLoop(Input& src);

	void cmdRun(const string& path);
#include "part_explorer.h"
#include "part_doc.h"
#include "part_history.h"
#include "part_search.h"
#include "part_tools.h"
};
