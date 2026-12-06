#pragma once
#include "enginedata.h"
#include "enginestringhelp.h"
#include "../basic structures/bplus.h"
#include "../basic structures/graph.h"
using namespace std;

/// complete 

const int docmax = 50;

class Engine {
	FileTree files;
	bool quiet;
	int clock; unsigned long long nextLine; unsigned int nextFile;
	int binfilecount, visitCtr;
	FileNode* currdir; Doc* activedoc;
	HashMap<unsigned long long, Doc*, HId> docById;
	CommitDAG dag;
	DynamicArray<Doc*> docs;
	DynamicArray<BinItem*> bin;
	BPlus index;
	CountingBloom bl;
	HashMap<string, char, HStr> blocked;
	long avoided;
	bool script, checkOn, halted, exiting;
	long checkCount;
	LogFuncs LF;
	Graph docgraph;
public:
	Input* input;
	Engine(int order = 4, bool q = false) : quiet(q), index(order),
		clock(0), nextLine(0), nextFile(0), binfilecount(0), visitCtr(0),
		currdir(files.getRoot()), activedoc(nullptr),
		bl(1024, 3), avoided(0), script(false), checkOn(false), halted(false), exiting(false),
		checkCount(0), LF(quiet), input(nullptr) {
	}

	~Engine() {
		for (int i = 0; i < docs.size(); i++) deallocate(docs[i]);
		for (int i = 0; i < bin.size(); i++) {
			files.freeSubtree(bin[i]->node);
			deallocate(bin[i]);
		}
	}

	bool isHalted() { return halted; }
	bool isOn() { return checkOn; }
	int getCheckCount() { return checkCount; }
	Doc* currentDoc() { return activedoc; }

	/// all core stuff
	void execute(const string& line);
	void run(Input& src);

private:

	string directorystr();
	bool readAnswer(string& a);
	/// core.cpp end


	/// explorer.cpp start
	Doc* getdoc(const string& abs);
	Doc* getdocfromrelative(const string& a);
	FileNode* activedirectory();
	string display(Doc* d);
	string display(const string& abs);
	void cd(const string& a);
	bool doclimitreached();
	bool validfilename(const string& name, FileNode* par);
	void mkdir(const string& name);
	void New(const string& name);
	void open(const string& a);
	void ls(DynamicArray<string>& t);
	void star(const string& a, bool on);
	void details(const string& a);
	Doc* firstStaged(FileNode* n);
	int doccount(FileNode* n);
	void deletesubtree(FileNode* n);
	void rm(const string& a);
	void movetobin();
	void DFSstoredocs(FileNode* n, DynamicArray<Doc*>& out);
	string freeNameFor(FileNode* folder, const string& wanted);
	void restore(const string& a);
	void killSubtree(FileNode* n, int& cnt);
	void EmptyBin();
	/// explorer.cpp end

	/// doc.cpp start
	Doc* newDocRaw(FileNode* node);
	Doc* newDoc(FileNode* node);
	void killDoc(Doc* d);
	void as(DynamicArray<string>& t, const string& tail);
	void doInsert(Doc* d, int pos, const string& text, const string& currentauthor);
	void embed(Doc* d, const string& currentauthor, const string& name);
	int blockedCount(Doc* d);
	void showDoc(Doc* d, int indent, bool top);
	void Show();
	void Authors();
	void Tac(const string& a);
	void bloomOps(Bloom* b, CircularQueue<Operation>& ops);
	void Save();
	void Discard();
	/// doc.cpp end

	/// history.cpp start
	void setHead(Doc* d, CommitNode* c);
	void Log();
	void View(const string& a);
	void Fork(const string& src, const string& nn);
	void Common(const string& a, const string& b);
	int resolveConflict(unsigned long long id, const string& kind, const string& curTxt, const string& incTxt, HashMap<unsigned long long, int, HId>& dec);
	void Merge(const string& inName, const string& tgName);
	/// history.cpp end

	/// search.cpp start
	bool buildDocShingles(Doc* d, Sh& out);
	void freeShingleList(DynamicArray<Sh>& shList);
	string absRef(Doc* d, const string& t);
	bool wouldCycle(Doc* u, Doc* v, string& cyc);
	bool addRef(Doc* s, int k, const string& path, int d, string* cyc, int mode, int* where = 0);
	static void addDelta(DynamicArray<Delta>& a, int k, const string& path, int d);
	void textDeltas(Doc* doc, const string& text, int sign, DynamicArray<Delta>& out);
	bool applyGraphOps(Doc* d, CircularQueue<Operation>& ops, string& cyc);
	void rebuildGraph(Doc* d);
	void healAll();
	void idxAdd(Doc* d, unsigned long long line, const string& text);
	void idxDel(Doc* d, unsigned long long line, const string& text);
	void indexOps(Doc* d, CircularQueue<Operation>& ops);
	void Search(const string& arg);
	void Backlinks();
	void Related(const string& a);
	void Broken();
	void Orphans();
	void Similar(DynamicArray<string>& t);
	void pairCounts(Sh& A, Sh& B, long& ab, long& ba, long& eab, long& eba);
	bool blockedWordOk(const string& w);
	bool isBlockedTok(const string& tok);
	void warnText(int n, const string& text);
	void Block(const string& a);
	void Unblock(const string& a);
	void Blocked();
	void Fptest(const string& kind, const string& ms, const string& ks, const string& ns);
	/// search.cpp end

	/// tools.cpp start
	bool checkTreesAndDag();
	bool checkInvertedIndex(DynamicArray<AVLTree*>& savedTrees);
	bool checkBloomFilters(DynamicArray<AVLTree*>& savedTrees);
	bool checkGraphs(DynamicArray<AVLTree*>& savedTrees);
	bool checkBlocklist();
	void finishCheck();
	void Check(const string& a);
	bool fail(const string& name, const string& detail);
	bool runCheck();
	bool checkInner(DynamicArray<AVLTree*>& sv);
	/// tools.cpp end
};


// fuzzing
const int BP_FUZZ_ORDER = 3;

static int rnd(unsigned int& st, int n) {  
	st = (unsigned int)(((unsigned long long)st * 1103515245ULL + 12345ULL) % 2147483648ULL);
	return ((st >> 8) % (unsigned int)n);
}
static string fuzzDocName(unsigned int& st) {
	return "d" + to_string(1 + rnd(st, 6)) + ".txt";
}

static string fuzzText(unsigned int& st) {
	static const char* W[] = { "eggs", "flour", "milk", "honey", "maple", "syrup", "pan", "salt", "sugar", "cake", "spam", "oven" };
	string s;
	int nw = 1 + rnd(st, 5);
	for (int i = 0; i < nw; i++) {
		if (i) s += " ";
		s += W[rnd(st, 12)];
	}
	int x = rnd(st, 14);
	if (x == 0) s += " [[" + fuzzDocName(st) + "]]";
	if (x == 1) s += " {{embed:" + fuzzDocName(st) + "}}";
	return "\"" + s + "\"";
}

static string genLine(Engine& e, unsigned int& st) {
	bool temp = false; LogFuncs LF(temp);
	static const char* W[] = { "eggs", "flour", "milk", "honey", "maple", "syrup", "pan", "salt", "sugar", "cake", "spam", "oven" };
	static const char* A[] = { "alice", "bob", "carol" };

	int r = rnd(st, 100);
	bool needDoc = (r >= 23 && r < 80) || r == 94 || r == 97 || r == 98 || r == 99;
	if (needDoc && !e.currentDoc()) return "open " + fuzzDocName(st);
	string au = A[rnd(st, 3)];
	int sz = e.currentDoc() ? e.currentDoc()->tree.size() : 0;
	if (r < 4) return "mkdir f" + LF.stringifynum(1 + rnd(st, 2));
	if (r < 8) { int x = rnd(st, 3); return x == 0 ? string("cd ..") : x == 1 ? string("cd /") : "cd f" + LF.stringifynum(1 + rnd(st, 2)); }
	if (r < 16) return "new " + fuzzDocName(st);
	if (r < 23) return "open " + fuzzDocName(st);
	if (r < 49) return "as " + au + " add " + fuzzText(st);
	if (r < 56) return "as " + au + " insert " + LF.stringifynum(1 + rnd(st, sz + 1)) + " " + fuzzText(st);
	if (r < 63) return sz ? "as " + au + " edit " + LF.stringifynum(1 + rnd(st, sz)) + " " + fuzzText(st) : "as " + au + " add " + fuzzText(st);
	if (r < 69) return sz ? "as " + au + " delete " + LF.stringifynum(1 + rnd(st, sz)) : "as " + au + " add " + fuzzText(st);
	if (r < 77) return "save";
	if (r < 80) return "discard";
	if (r < 84) return "fork " + fuzzDocName(st) + " " + fuzzDocName(st);
	if (r < 89) return "merge " + fuzzDocName(st) + " into " + fuzzDocName(st);
	if (r == 89) return (rnd(st, 2) ? "star " : "unstar ") + fuzzDocName(st);
	if (r == 90) return rnd(st, 4) ? "rm " + fuzzDocName(st) : "rm f" + LF.stringifynum(1 + rnd(st, 2));
	if (r == 91) return "restore " + LF.stringifynum(1 + rnd(st, 4));
	if (r == 92) return rnd(st, 3) == 0 ? string("emptybin") : string("bin");
	if (r == 93) return (rnd(st, 2) ? "block " : "unblock ") + string("spam");
	if (r == 94) return "as " + au + " embed " + fuzzDocName(st);
	if (r == 95) { string w = W[rnd(st, 12)]; return rnd(st, 2) ? "search " + w : "search " + w.substr(0, 2) + "*"; }
	if (r == 96) return "similar 3 30";
	if (r == 97) return rnd(st, 2) ? string("backlinks") : string("related 2");
	if (r == 98) { int x = rnd(st, 4); return x == 0 ? string("broken") : x == 1 ? string("orphans") : x == 2 ? string("log") : string("view c1"); }
	int x = rnd(st, 4);
	return x == 0 ? string("show") : x == 1 ? string("authors") : x == 2 ? string("ls") : string("props " + fuzzDocName(st));
}

struct FuzzInput: public Input {   
	unsigned int* st; ofstream* f;
	bool line(string& o) {
		o = (rnd(*st, 2) == 0) ? "keep" : "take";
		(*f) << o << "\n"; f->flush();
		return true;
	}
	bool isScript() { return false; }

	FuzzInput(): st(nullptr), f(nullptr)
	{
	}
};

inline void Fuzz(const string& ss, const string& cs) {
	bool temp=false; LogFuncs LF(temp);
	int seed, count;
	if (!integerr(ss, seed) || !integerr(cs, count)) { LF.usage("fuzz <seed> <count>"); return; }
	string fname = "fuzz_" + ss + ".txt";
	ofstream f(fname.c_str());
	if (!f) { LF.printerr("cannot write " + fname); return; }
	unsigned int st = (unsigned int)seed;
	Engine fe(BP_FUZZ_ORDER, true);
	FuzzInput fi; fi.st = &st; fi.f = &f;
	fe.input = &fi;
	f << "check on\n";
	fe.execute("check on");
	int ran = 0;
	for (int i = 0; i < count && !fe.isHalted(); i++) {
		string line = genLine(fe, st);
		f << line << "\n"; f.flush();
		fe.execute(line);
		ran++;
	}
	LF.print_wline("fuzz " + ss + ": " + LF.stringifynum(ran) + " commands run, written to " + fname);
	if (!fe.isHalted()) LF.print_wline("invariants: all ok (checked after " + LF.stringifynum(fe.getCheckCount()) + " commands)");
}
