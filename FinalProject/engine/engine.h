#pragma once
#include "enginedata.h"
#include "tokenisehelp.h"
using namespace std;

/// DONE TIL HERE

void cmdFuzz(const string& ss, const string& cs);
struct FuzzIn;

class Engine {
	void freeFN(FileNode* n) {
		for (int i = 0; i < n->child.size(); i++) freeFN(n->child[i]);
			deallocate(n);
	}
	int bpOrder; bool quiet;
	int tick; unsigned long long nextLine; unsigned int nextFile, nextCommit;
	int binCtr, stampCtr, visitCtr;
	FileNode* root; FileNode* cwd; Doc* cur;
	HashMap<string, FileNode*, HStr> paths;
	HashMap<unsigned long long, Doc*, HId> docById;
	HashMap<unsigned long long, CommitNode*, HId> commits;
	DynamicArray<Doc*> docs;
	DynamicArray<BinItem*> bin;
	BPlus index;
	CountingBloom bl;
	HashMap<string, char, HStr> blocked;
	long avoided;
	 bool script, checkOn, halted, exiting;
	long checkCount; unsigned int bloomM, bloomK;
	LogFuncs LF;
public:
	Input* input;
	Engine(int order, bool q) : bpOrder(order), quiet(q), index(order),  // given stuff
		tick(0), nextLine(0), nextFile(0), nextCommit(0), binCtr(0), stampCtr(0), visitCtr(0), // initial 
		cur(nullptr), 
		bl(1024, 3), avoided(0), input(nullptr), script(false),
		checkOn(false), halted(false), exiting(false), checkCount(0), bloomM(32768), bloomK(3),	LF(quiet),
		root(allocate<FileNode>()), cwd(root) { // directory to start off
		root->path = "/";
		paths.put("/", root);
	}
	Engine(): bpOrder(BP_ORDER), quiet(false), index(BP_ORDER),  // given stuff
		tick(0), nextLine(0), nextFile(0), nextCommit(0), binCtr(0), stampCtr(0), visitCtr(0), // initial 
		cur(nullptr), 
		bl(1024, 3), avoided(0), input(nullptr), script(false),
		checkOn(false), halted(false), exiting(false), checkCount(0), bloomM(32768), bloomK(3),	LF(quiet),
		root(allocate<FileNode>()), cwd(root) { // directory to start off
		root->path = "/";
		paths.put("/", root);
	}
	~Engine() {
		for (int i = 0; i < docs.size(); i++) deallocate(docs[i]);
		for (int i = 0; i < commits.nb; i++)
			for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next)
				deallocate(x->val);
		for (int i = 0; i < bin.size(); i++) { freeFN(bin[i]->node); deallocate(bin[i]); }
		freeFN(root);
	}
	bool isHalted() { return halted; }
	bool isOn() { return checkOn; }
	int getCheckCount() { return checkCount; }
	Doc* currentDoc() { return cur; }

	/// all core stuff
	void execute(const string& line);
	void run(Input& src);
	void finishCheck();

private:

	string crumb();
	bool textArg(const string& tail, string& out);
	bool readAnswer(string& a);
	void cmdRun(const string& path);
	/// core.cpp end


	/// explorer.cpp start
	static bool validName(const string& s);
	bool validAuthor(const string& s);
	static string joinPath(FileNode* par, const string& name);
	static FileNode* findKid(FileNode* par, const string& name);
	FileNode* mkNode(FileNode* par, const string& name, bool file);
	static bool pushSegs(const string& s, DynamicArray<string>& seg, bool dots);
	bool norm(const string& p, string& out);
	FileNode* lookup(const string& p);
	Doc* docAt(const string& abs);
	Doc* resolveDoc(const string& a);
	FileNode* refFolder();
	string dispName(Doc* d);
	string dispPath(const string& abs);
	void cmdCd(const string& a);
	bool docLimit();
	bool nameOk(const string& name, FileNode* par);
	void cmdMkdir(const string& name);
	void cmdNew(const string& name);
	void cmdOpen(const string& a);
	static string extOf(const string& n);
	long docBytes(Doc* d);
	long keystringifynum(FileNode* f, int key);
	int keyCmp(FileNode* a, FileNode* b, int key);
	void cmdLs(DynamicArray<string>& t);
	string fileLine(FileNode* f);
	void cmdStar(const string& a, bool on);
	void cmdProps(const string& a);
	static bool isAncestorOrSame(FileNode* anc, FileNode* n);
	Doc* firstStaged(FileNode* n);
	int countDocs(FileNode* n);
	void binSubtree(FileNode* n);
	void cmdRm(const string& a);
	void cmdBin();
	static string restoredName(const string& nm);
	void relink(FileNode* n);
	void collectDocs(FileNode* n, DynamicArray<Doc*>& out);
	void cmdRestore(const string& a);
	void killSubtree(FileNode* n, int& cnt);
	void cmdEmptyBin();
	/// explorer.cpp end

	/// doc.cpp start
	Doc* newDocRaw(FileNode* node);
	Doc* newDoc(FileNode* node);
	void killDoc(Doc* d);
	static void applyFwd(LineTree& t, const Operation& o);
	static void applyInv(LineTree& t, const Operation& o);
	void cmdAs(DynamicArray<string>& t, const string& tail);
	void doInsert(Doc* d, int pos, const string& text, const string& currentauthor);
	void cmdEmbed(Doc* d, const string& currentauthor, const string& name);
	int blockedCount(Doc* d);
	void showDoc(Doc* d, int indent, bool top);
	void cmdShow();
	void cmdAuthors();
	void cmdTac(const string& a);
	void bloomOps(Bloom* b, CircularQueue<Operation>& ops);
	void cmdSave();
	void cmdDiscard();
	/// doc.cpp end

	/// history.cpp start
	CommitNode* newCommit(CommitNode* p1, CommitNode* p2);
	void release(CommitNode* c);
	void setHead(Doc* d, CommitNode* c);
	int stamp(CommitNode* h, int which, DynamicArray<CommitNode*>* list);
	void lcaOf(Doc* a, Doc* b, CommitNode*& lca, DynamicArray<CommitNode*>& la, DynamicArray<CommitNode*>& lb, int& sa, int& sb);
	void replay(CommitNode* head, LineTree& t);
	void cmdLog();
	void cmdView(const string& a);
	void cmdFork(const string& src, const string& nn);
	void cmdCommon(const string& a, const string& b);
	int resolveConflict(unsigned long long id, const string& kind, const string& curTxt, const string& incTxt, HashMap<unsigned long long, int, HId>& dec);
	void cmdMerge(const string& inName, const string& tgName);
	/// history.cpp end

	/// search.cpp start
	static bool validRef(const string& t);
	string absRef(Doc* d, const string& t);
	static void scanRefs(const string& text, int kind, DynamicArray<string>& out);
	static Edge* findEdge(DynamicArray<Edge>& a, unsigned int other);
	static void dropEdge(DynamicArray<Edge>& a, unsigned int other);
	static void bump(DynamicArray<Edge>& a, unsigned int other, int d);
	void edgeAdd(Doc* s, Doc* t, int k, int d);
	void unresAdd(Doc* s, int k, const string& path, int d);
	static int unresCount(Doc* s, int k, const string& path);
	bool wouldCycle(Doc* u, Doc* v, string& cyc);
	bool addRef(Doc* s, int k, const string& path, int d, string* cyc, int mode, int* where = 0);
	static void addDelta(DynamicArray<Delta>& a, int k, const string& path, int d);
	void textDeltas(Doc* doc, const string& text, int sign, DynamicArray<Delta>& out);
	bool applyGraphOps(Doc* d, CircularQueue<Operation>& ops, string& cyc);
	void detachGraph(Doc* d);
	void rebuildGraph(Doc* d);
	void healAll();
	void idxAdd(Doc* d, unsigned long long line, const string& text);
	void idxDel(Doc* d, unsigned long long line, const string& text);
	void indexOps(Doc* d, CircularQueue<Operation>& ops);
	void cmdSearch(const string& arg);
	void cmdBacklinks();
	void cmdRelated(const string& a);
	void cmdBroken();
	void cmdOrphans();
	struct Sh { Doc* d; int n; Bloom* bf; HashMap<string, char, HStr>* set; DynamicArray<string>* list; };
	void cmdSimilar(DynamicArray<string>& t);
	void pairCounts(Sh& A, Sh& B, long& ab, long& ba, long& eab, long& eba);
	static void pickPair(long x1, long d1, long x2, long d2, long& n, long& d);
	static double pickFrac(long x1, long d1, long x2, long d2);
	bool blockedWordOk(const string& w);
	bool isBlockedTok(const string& tok);
	void warnText(int n, const string& text);
	void cmdBlock(const string& a);
	void cmdUnblock(const string& a);
	void cmdBlocked();
	void cmdFptest(const string& kind, const string& ms, const string& ks, const string& ns);
	/// search.cpp end

	/// tools.cpp start
	void cmdCheck(const string& a);
	bool fail(const string& name, const string& detail);
	bool cycRec(Doc* d, int gray, int black);
	bool runCheck();
	bool checkInner(DynamicArray<LineTree*>& sv);
	/// tools.cpp end
};

static int rnd(unsigned int& st, int n) {               // state = (state * 1103515245 + 12345) mod 2^31
	st = (unsigned int)(((unsigned long long)st * 1103515245ULL + 12345ULL) % 2147483648ULL);
	return ((st >> 8) % (unsigned int)n);
}
static string genLine(Engine& e, unsigned int& st) {
	bool temp=false; LogFuncs LF(temp);
	static const char* W[] = { "eggs", "flour", "milk", "honey", "maple", "syrup", "pan", "salt", "sugar", "cake", "spam", "oven" };
	static const char* A[] = { "alice", "bob", "carol" };
	auto docn = [&]() { return "d" + LF.stringifynum(1 + rnd(st, 6)) + ".txt"; };
	auto text = [&]() {
		string s; int nw = 1 + rnd(st, 5);
		for (int i = 0; i < nw; i++) { if (i) s += " "; s += W[rnd(st, 12)]; }
		int x = rnd(st, 14);
		if (x == 0) s += " [[" + docn() + "]]";
		if (x == 1) s += " {{embed:" + docn() + "}}";
		return "\"" + s + "\"";
		};
	int r = rnd(st, 100);
	bool needDoc = (r >= 23 && r < 80) || r == 94 || r == 97 || r == 98 || r == 99;
	if (needDoc && !e.currentDoc()) return "open " + docn();
	string au = A[rnd(st, 3)]; //he
	int sz = e.currentDoc() ? e.currentDoc()->tree.size() : 0;
	if (r < 4) return "mkdir f" + LF.stringifynum(1 + rnd(st, 2));
	if (r < 8) { int x = rnd(st, 3); return x == 0 ? string("cd ..") : x == 1 ? string("cd /") : "cd f" + LF.stringifynum(1 + rnd(st, 2)); }
	if (r < 16) return "new " + docn();
	if (r < 23) return "open " + docn();
	if (r < 49) return "as " + au + " add " + text();
	if (r < 56) return "as " + au + " insert " + LF.stringifynum(1 + rnd(st, sz + 1)) + " " + text();
	if (r < 63) return sz ? "as " + au + " edit " + LF.stringifynum(1 + rnd(st, sz)) + " " + text() : "as " + au + " add " + text();
	if (r < 69) return sz ? "as " + au + " delete " + LF.stringifynum(1 + rnd(st, sz)) : "as " + au + " add " + text();
	if (r < 77) return "save";
	if (r < 80) return "discard";
	if (r < 84) return "fork " + docn() + " " + docn();
	if (r < 89) return "merge " + docn() + " into " + docn();
	if (r == 89) return (rnd(st, 2) ? "star " : "unstar ") + docn();
	if (r == 90) return rnd(st, 4) ? "rm " + docn() : "rm f" + LF.stringifynum(1 + rnd(st, 2));
	if (r == 91) return "restore " + LF.stringifynum(1 + rnd(st, 4));
	if (r == 92) return rnd(st, 3) == 0 ? string("emptybin") : string("bin");
	if (r == 93) return (rnd(st, 2) ? "block " : "unblock ") + string("spam");
	if (r == 94) return "as " + au + " embed " + docn();
	if (r == 95) { string w = W[rnd(st, 12)]; return rnd(st, 2) ? "search " + w : "search " + w.substr(0, 2) + "*"; }
	if (r == 96) return "similar 3 30";
	if (r == 97) return rnd(st, 2) ? string("backlinks") : string("related 2");
	if (r == 98) { int x = rnd(st, 4); return x == 0 ? string("broken") : x == 1 ? string("orphans") : x == 2 ? string("log") : string("view c1"); }
	int x = rnd(st, 4);
	return x == 0 ? string("show") : x == 1 ? string("authors") : x == 2 ? string("ls") : string("props " + docn());
}
struct FuzzIn : Input {                        // answers merge prompts and records them
	unsigned int* st; ofstream* f;
	bool line(string& o) {
		o = (rnd(*st, 2) == 0) ? "keep" : "take";
		(*f) << o << "\n"; f->flush();
		return true;
	}
	bool isScript() { return false; }
};

inline void cmdFuzz(const string& ss, const string& cs) {
	bool temp=false; LogFuncs LF(temp);
	int seed, count;
	if (!integerr(ss, seed) || !integerr(cs, count)) { LF.usage("fuzz <seed> <count>"); return; }
	string fname = "fuzz_" + ss + ".txt";
	ofstream f(fname.c_str());
	if (!f) { LF.printerr("cannot write " + fname); return; }
	unsigned int st = (unsigned int)seed;
	Engine fe(BP_FUZZ_ORDER, true);                        // fresh engine, B+ tree order 3, output muted
	FuzzIn fi; fi.st = &st; fi.f = &f;
	fe.input = &fi;
	f << "check on\n";
	fe.execute("check on");
	int ran = 0;
	for (int i = 0; i < count && !fe.isHalted(); i++) {
		string line = genLine(fe, st);
		f << line << "\n"; f.flush();          // written as generated, so a crash can be replayed
		fe.execute(line);
		ran++;
	}
	LF.print_wline("fuzz " + ss + ": " + LF.stringifynum(ran) + " commands run, written to " + fname);
	if (!fe.isHalted()) LF.print_wline("invariants: all ok (checked after " + LF.stringifynum(fe.getCheckCount()) + " commands)");
}
