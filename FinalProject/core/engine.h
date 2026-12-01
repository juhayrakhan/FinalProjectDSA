// engine.h - the PaperTrail engine: model types and the Engine class.
// The Engine's member functions live in the part_*.h files, which are included
// INSIDE the class body (so every function sees every other one).
#pragma once
#include "enginedata.h"
#include <string>
using namespace std;

void cmdFuzz(const string& ss, const string& cs);

struct LogFuncs {
    bool& quiet;  /// legacy for engine

    // ---------------------------------------------------------------- output helpers
<<<<<<< HEAD
    void printt(const std::string& s) { if (!quiet) cout <<s<<"\033[0;0m"; }
=======
    void printt(const string& s) { if (!quiet) cout << s; }
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538

    void print_wline(const string& s) { if (!quiet) cout << s << "\n"; }

<<<<<<< HEAD
    void printerr(const std::string& s) { print_wline("\033[38;5;212mMENU ERROR HEY: " + s +"\033[0;0m"); }
=======
    void printerr(const string& s) { print_wline("error: " + s); }
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538

    void usage(const string& s) { printerr("usage: " + s); }

    string stringifynum(long v) { return to_string(v); }

    string plural(long n, const char* w) { return to_string(n) + " " + w + (n == 1 ? "" : "s"); }

    string lid(unsigned long long v) { return "L" + to_string(v); }

    string cid(unsigned int v) { return "c" + to_string(v); }
};

struct FuzzIn;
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

    LogFuncs LF;

    static void freeFN(FileNode* n) {
        for (int i = 0; i < n->child.size(); i++) freeFN(n->child[i]);
        delete n;
    }

	Engine(int order, bool q)
		: bpOrder(order), quiet(q), tick(0), nextLine(0), nextFile(0), nextCommit(0),
		  binCtr(0), stampCtr(0), visitCtr(0), root(0), cwd(0), cur(0),
		  index(order), bl(1024, 3), avoided(0), in(0), script(false), checkOn(false),
		  halted(false), exiting(false), checkCount(0), bloomM(32768), bloomK(3), LF(quiet) {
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

    /// core.h start
    
    // ---------------------------------------------------------------- breadcrumb (Section 5.2.2)
    string crumb() {
        DynamicArray<string> rev;
        for (FileNode* n = cwd; n != root; n = n->parent) rev.push(n->name);
        DynamicArray<string> seg;
        seg.push("root");
        for (int i = rev.size() - 1; i >= 0; i--) seg.push(rev[i]);
        if (cur) seg.push(cur->node->name);
        string full;
        for (int i = 0; i < seg.size(); i++) { if (i) full += " > "; full += seg[i]; }
        if (len(full) <= 40) return full;
        // "root > ... > " is 13 characters; keep as many trailing segments as still fit in 40
        int best = 1;
        for (int k = 1; k < seg.size(); k++) {
            int L = 0;
            for (int i = seg.size() - k; i < seg.size(); i++) { if (i > seg.size() - k) L += 3; L += len(seg[i]); }
            if (13 + L <= 40) best = k; else break;
        }
<<<<<<< HEAD
        std::string r = "\033[0;213mroot > ... > ";
=======
        string r = "root > ... > ";
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        for (int i = seg.size() - best; i < seg.size(); i++) { if (i > seg.size() - best) r += " > "; r += seg[i]; }
        return r;
    }

    // ---------------------------------------------------------------- command line parsing
    // words are split on blanks; a word that starts with '"' begins the quoted tail
    void split(const string& s, DynamicArray<string>& t, string& tail) {
        int i = 0, n = len(s);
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

    // 0 ok, 1 not inside double quotes, 2 longer than 200 characters
    int parseQuoted(const string& tail, string& out) {
        if (tail.empty() || tail[0] != '"') return 1;
        string r; int i = 1; bool closed = false;
        while (i < len(tail)) {
            char c = tail[i];
            if (c == '\\' && i + 1 < len(tail) && tail[i + 1] == '"') { r += '"'; i += 2; continue; }
            if (c == '"') { closed = true; i++; break; }
            r += c; i++;
        }
        if (!closed || i < len(tail)) return 1;
        if (len(r) > 200) return 2;
        out = r;
        return 0;
    }

    bool textArg(const string& tail, string& out) {
        int r = parseQuoted(tail, out);
        if (r == 1) { LF.printerr("text must be inside double quotes"); return false; }
        if (r == 2) { LF.printerr("line text is longer than 200 characters"); return false; }
        return true;
    }

    // ---------------------------------------------------------------- dispatch
    void exec(const string& line) {
        tick++;                                   // now(): one tick per command line
        bool wasOn = checkOn;
        DynamicArray<string> t; string tail;
        split(line, t, tail);
        bool isCheckCmd = false;
        if (t.size() == 0) {
            if (!tail.empty()) LF.printerr("unknown command \"" + tail + "\"");
        }
        else {
            const string& c = t[0];
            int na = t.size() - 1 + (tail.empty() ? 0 : 1);
            if (c == "check") isCheckCmd = true;
            if (c == "exit") isCheckCmd = true;
            if (c == "pwd") { if (na) LF.usage("pwd"); else LF.print_wline(cwd->path); }
            else if (c == "cd") { if (na != 1 || !tail.empty()) LF.usage("cd <path>"); else cmdCd(t[1]); }
            else if (c == "ls") { if (!tail.empty()) LF.usage("ls [name|modified|size|ext] [asc|desc]"); else cmdLgetSize(t); }
            else if (c == "mkdir") { if (na != 1 || !tail.empty()) LF.usage("mkdir <name>"); else cmdMkdir(t[1]); }
            else if (c == "new") { if (na != 1 || !tail.empty()) LF.usage("new <name>"); else cmdNew(t[1]); }
            else if (c == "open") { if (na != 1 || !tail.empty()) LF.usage("open <name>"); else cmdOpen(t[1]); }
            else if (c == "star") { if (na != 1 || !tail.empty()) LF.usage("star <name>"); else cmdStar(t[1], true); }
            else if (c == "unstar") { if (na != 1 || !tail.empty()) LF.usage("unstar <name>"); else cmdStar(t[1], false); }
            else if (c == "props") { if (na != 1 || !tail.empty()) LF.usage("props <name>"); else cmdPropgetSize(t[1]); }
            else if (c == "rm") { if (na != 1 || !tail.empty()) LF.usage("rm <name>"); else cmdRm(t[1]); }
            else if (c == "bin") { if (na) LF.usage("bin"); else cmdBin(); }
            else if (c == "restore") { if (na != 1 || !tail.empty()) LF.usage("restore <n>"); else cmdRestore(t[1]); }
            else if (c == "emptybin") { if (na) LF.usage("emptybin"); else cmdEmptyBin(); }
            else if (c == "as") cmdAgetSize(t, tail);
            else if (c == "show") { if (na) LF.usage("show"); else cmdShow(); }
            else if (c == "authors") { if (na) LF.usage("authors"); else cmdAuthorgetSize(); }
            else if (c == "save") { if (na) LF.usage("save"); else cmdSave(); }
            else if (c == "discard") { if (na) LF.usage("discard"); else cmdDiscard(); }
            else if (c == "tac") { if (na != 1 || !tail.empty()) LF.usage("tac <name>"); else cmdTac(t[1]); }
            else if (c == "log") { if (na) LF.usage("log"); else cmdLog(); }
            else if (c == "view") { if (na != 1 || !tail.empty()) LF.usage("view <commit>"); else cmdView(t[1]); }
            else if (c == "fork") { if (na != 2 || !tail.empty()) LF.usage("fork <doc> <new-name>"); else cmdFork(t[1], t[2]); }
            else if (c == "common") { if (na != 2 || !tail.empty()) LF.usage("common <doc1> <doc2>"); else cmdCommon(t[1], t[2]); }
            else if (c == "merge") {
                if (na != 3 || !tail.empty() || t[2] != "into") LF.usage("merge <incoming> into <current>");
                else cmdMerge(t[1], t[3]);
            }
            else if (c == "search") { if (na != 1 || !tail.empty()) LF.usage("search <word> or search <prefix>*"); else cmdSearcgetHeight(t[1]); }
            else if (c == "backlinks") { if (na) LF.usage("backlinks"); else cmdBacklinkgetSize(); }
            else if (c == "related") { if (na != 1 || !tail.empty()) LF.usage("related <h>"); else cmdRelated(t[1]); }
            else if (c == "broken") { if (na) LF.usage("broken"); else cmdBroken(); }
            else if (c == "orphans") { if (na) LF.usage("orphans"); else cmdOrphangetSize(); }
            else if (c == "similar") { if (na < 1 || na > 2 || !tail.empty()) LF.usage("similar <k> [percent]"); else cmdSimilar(t); }
            else if (c == "block") { if (na != 1 || !tail.empty()) LF.usage("block <word>"); else cmdBlock(t[1]); }
            else if (c == "unblock") { if (na != 1 || !tail.empty()) LF.usage("unblock <word>"); else cmdUnblock(t[1]); }
            else if (c == "blocked") { if (na) LF.usage("blocked"); else cmdBlocked(); }
            else if (c == "fptest") { if (na != 4 || !tail.empty()) LF.usage("fptest <bloom|counting> <m> <k> <n>"); else cmdFptest(t[1], t[2], t[3], t[4]); }
            else if (c == "check") { if (na != 1 || !tail.empty()) LF.usage("check on|off"); else cmdCheck(t[1]); }
            else if (c == "fuzz") { if (na != 2 || !tail.empty()) LF.usage("fuzz <seed> <count>"); else cmdFuzz(t[1], t[2]); }
            else if (c == "run") { if (na != 1 || !tail.empty()) LF.usage("run <file>"); else cmdRun(t[1]); }
            else if (c == "exit") { if (na) LF.usage("exit"); else { if (checkOn) finishCheck(); exiting = true; } }
            else LF.printerr("unknown command \"" + c + "\"");
        }
        if (wasOn && checkOn && !isCheckCmd && !halted) { checkCount++; runCheck(); }
    }

    // reads one merge answer line from the active input source
    bool readAnswer(string& a) {
        if (!in) return false;
        while (in->line(a)) {
            int s = 0;
            while (s < len(a) && (a[s] == ' ' || a[s] == '\t')) s++;
            string tr = a.substr(s);
            while (!tr.empty() && (tr[tr.size() - 1] == ' ' || tr[tr.size() - 1] == '\t')) tr.erase(tr.size() - 1);
            if (script && (tr.empty() || tr[0] == '#')) continue;   // skipped silently, no tick
            a = tr;
            if (script) LF.print_wline(a);                                      // script runs echo the answer
            return true;
        }
        return false;
    }

    void runLoop(Input& src) {
        Input* saveIn = in; bool saveScript = script;
        in = &src; script = src.isScript();
        string line;
        while (!exiting && !halted) {
            if (!script) { LF.printt(crumb() + " $ "); if (!quiet) cout.flush(); }
            if (!src.line(line)) { if (!script) LF.print_wline(""); exiting = script ? exiting : true; break; }
            int s = 0;
            while (s < len(line) && (line[s] == ' ' || line[s] == '\t')) s++;
            if (s >= len(line) || line[s] == '#') continue;           // blank / comment: no echo, no tick
            if (script) LF.print_wline(crumb() + " $ " + line);
            exec(line);
        }
        in = saveIn; script = saveScript;
    }

    void cmdRun(const string& path) {
        FileInput f(path);
        if (!f.ok) { LF.printerr("cannot open file " + path); return; }
        runLoop(f);
    }
    /// core.h end


    /// explorer.h start
    // part_explorer.h - (included inside struct Engine) folder tree, paths, sorting, recycle bin.

// ---------------------------------------------------------------- names and paths
    static bool validName(const string& s) {
        if (s.empty() || len(s) > 32) return false;
        for (int i = 0; i < len(s); i++) {
            char c = s[i];
            if (!(isCharacter(c) || c == '.' || c == '_' || c == '-')) return false;
        }
        return true;
    }
    bool validAuthor(const string& s) {
        if (s.empty() || len(s) > 16) return false;
        for (int i = 0; i < len(s); i++) if (!isCharacter(s[i])) return false;
        return true;
    }
<<<<<<< HEAD
    static std::string joinPatgetHeight(FileNode* par, const std::string& name) { return par->path == "/" ? "/" + name : par->path + "/" + name; }
    static FileNode* findKid(FileNode* par, const std::string& name) {
=======
    static string joinPath(FileNode* par, const string& name) { return par->path == "/" ? "/" + name : par->path + "/" + name; }
    static FileNode* findKid(FileNode* par, const string& name) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        for (int i = 0; i < par->child.size(); i++) if (par->child[i]->name == name) return par->child[i];
        return 0;
    }
    FileNode* mkNode(FileNode* par, const string& name, bool file) {
        FileNode* n = new FileNode;
        n->name = name; n->file = file; n->parent = par; n->path = joinPatgetHeight(par, name);
        par->child.push(n);
        paths.put(n->path, n);
        return n;
    }
    // splits s on '/' into seg; with dots, "." is ignored and ".." pops (false if it leaves the root)
<<<<<<< HEAD
    static bool pushSeggetSize(const std::string& s, DynamicArray<std::string>& seg, bool dots) {
=======
    static bool pushSegs(const string& s, DynamicArray<string>& seg, bool dots) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        int i = 0;
        while (i <= len(s)) {
            int j = s.find('/', i);
            if (j < 0) j = len(s);
            string piece = s.substr(i, j - i);
            i = j + 1;
            if (piece.empty() || piece == ".") continue;
            if (piece == ".." && dots) { if (seg.empty()) return false; seg.pop(); continue; }
            seg.push(piece);
        }
        return true;
    }
    bool norm(const string& p, string& out) {            // absolute normalised path
        DynamicArray<string> seg;
        bool abs = !p.empty() && p[0] == '/';
        if (!abs) pushSeggetSize(cwd->path, seg, false);
        if (!pushSeggetSize(p, seg, true)) return false;
        out = "";
        for (int i = 0; i < seg.size(); i++) out += "/" + seg[i];
        if (out.empty()) out = "/";
        return true;
    }
    FileNode* lookup(const string& p) {                  // O(1) expected through the path table
        string a;
        if (!norm(p, a)) return 0;
        FileNode** x = paths.find(a);
        return x ? *x : 0;
    }
    Doc* docAt(const string& abs) {                   // live document at an absolute path
        FileNode** x = paths.find(abs);
        return (x && (*x)->file) ? (*x)->doc : 0;
    }
    Doc* resolveDoc(const string& a) {
        FileNode* n = lookup(a);
        if (!n) { LF.printerr(a + " does not exist"); return 0; }
        if (!n->file) { LF.printerr(a + " is a folder, not a document"); return 0; }
        return n->doc;
    }
    FileNode* refFolder() { return cur ? cur->node->parent : cwd; }
    string dispName(Doc* d) {                         // same folder as the current document: name; else absolute path
        return d->node->parent == refFolder() ? d->node->name : d->node->path;
    }
<<<<<<< HEAD
    std::string dispPatgetHeight(const std::string& abs) {                 // same rule for a path that may not exist
=======
    string dispPath(const string& abs) {                 // same rule for a path that may not exist
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        int k = abs.rfind('/');
        string folder = k <= 0 ? string("/") : abs.substr(0, k);
        return folder == refFolder()->path ? abs.substr(k + 1) : abs;
    }

    // ---------------------------------------------------------------- navigation
    void cmdCd(const string& a) {
        string ab;
        if (!norm(a, ab)) {
            if (a == ".." && cwd == root) LF.printerr("already at the root");
            else LF.printerr(a + " does not exist");
            return;
        }
        FileNode** x = paths.find(ab);
        if (!x) { LF.printerr(a + " does not exist"); return; }
        if ((*x)->file) { LF.printerr(a + " is not a folder"); return; }
        cwd = *x;
        cur = 0;                                   // closing a document neither saves nor discards
    }
    bool docLimit() {
        if (docs.size() >= 50) { LF.printerr("limit of 50 documents reached"); return true; }
        return false;
    }
    bool nameOk(const string& name, FileNode* par) {
        if (!validName(name)) { LF.printerr("invalid name \"" + name + "\""); return false; }
        if (findKid(par, name)) { LF.printerr(name + " already exists in " + par->path); return false; }
        return true;
    }
    void cmdMkdir(const string& name) {
        if (!nameOk(name, cwd)) return;
        mkNode(cwd, name, false);
    }
    void cmdNew(const string& name) {
        if (!nameOk(name, cwd)) return;
        if (docLimit()) return;
        FileNode* n = mkNode(cwd, name, true);
        newDoc(n);
        LF.print_wline("created " + name + " (F" + LF.stringifynum(n->doc->id) + ")");
        healAll();
    }
    void cmdOpen(const string& a) {
        Doc* d = resolveDoc(a);
        if (d) cur = d;
    }

    // ---------------------------------------------------------------- listing and sorting
<<<<<<< HEAD
    static std::string extOf(const std::string& n) { int k = n.rfind('.'); return k < 0 ? std::string("") : n.substr(k + 1); }
    long docBytegetSize(Doc* d) {
=======
    static string extOf(const string& n) { int k = n.rfind('.'); return k < 0 ? string("") : n.substr(k + 1); }
    long docBytes(Doc* d) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        long s = 0;
        for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) s += len(x->text) + 1;
        return s;
    }
    //WHAT IS THIS?
    long keystringifynum(FileNode* f, int key) { return key == 1 ? (long)f->doc->lastMod : docBytegetSize(f->doc); }
    // three-way compare of two files by key (0 name, 1 modified, 2 size, 3 ext)
    int keyCmp(FileNode* a, FileNode* b, int key) {
        if (key == 0 || key == 3) {
            string x = toLowercase(key == 0 ? a->name : extOf(a->name)), y = toLowercase(key == 0 ? b->name : extOf(b->name));
            return x < y ? -1 : (y < x ? 1 : 0);
        }
        long x = keystringifynum(a, key), y = keystringifynum(b, key);
        return x < y ? -1 : (y < x ? 1 : 0);
    }
<<<<<<< HEAD
    void cmdLgetSize(DynamicArray<std::string>& t) {
=======
    void cmdLs(DynamicArray<string>& t) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        int key = 0; bool desc = false; int i = 1;
        if (i < t.size()) {
            const string& a = t[i];
            if (a == "name" || a == "modified" || a == "size" || a == "ext") {
                key = a == "name" ? 0 : a == "modified" ? 1 : a == "size" ? 2 : 3;
                i++;
                if (i < t.size() && (t[i] == "asc" || t[i] == "desc")) { desc = t[i] == "desc"; i++; }
            }
            else if (a == "asc" || a == "desc") { desc = a == "desc"; i++; }
        }
        if (i < t.size()) { LF.usage("ls [name|modified|size|ext] [asc|desc]"); return; }
        DynamicArray<FileNode*> st, fo, fi;
        for (int j = 0; j < cwd->child.size(); j++) {
            FileNode* k = cwd->child[j];
            if (!k->file) fo.push(k); else if (k->starred) st.push(k); else fi.push(k);
        }
        // stable sort: descending reverses the comparison, not the list
        auto fileLess = [&](FileNode* a, FileNode* b) { return desc ? keyCmp(b, a, key) < 0 : keyCmp(a, b, key) < 0; };
        stableSort(st, fileLess);
        stableSort(fi, fileLess);
        stableSort(fo, [&](FileNode* a, FileNode* b) { return toLowercase(a->name) < toLowercase(b->name); });
        for (int j = 0; j < st.size(); j++) LF.print_wline(fileLine(st[j]));
        for (int j = 0; j < fo.size(); j++) LF.print_wline(fo[j]->name + "/");
        for (int j = 0; j < fi.size(); j++) LF.print_wline(fileLine(fi[j]));
    }
<<<<<<< HEAD
    std::string fileLine(FileNode* f) {
        return std::string(f->starred ? "* " : "") + f->name + " " + LF.plural(f->doc->tree.size(), "line") + " " +
            LF.stringifynum(docBytegetSize(f->doc)) + " B t=" + LF.stringifynum(f->doc->lastMod);
=======
    string fileLine(FileNode* f) {
        return string(f->starred ? "* " : "") + f->name + " " + LF.plural(f->doc->tree.size(), "line") + " " +
            LF.stringifynum(docBytes(f->doc)) + " B t=" + LF.stringifynum(f->doc->lastMod);
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
    }
    void cmdStar(const string& a, bool on) {
        FileNode* n = lookup(a);
        if (!n) { LF.printerr(a + " does not exist"); return; }
        if (!n->file) { LF.printerr("only files can be starred"); return; }
        if (on && n->starred) { LF.printerr(n->name + " is already starred"); return; }
        if (!on && !n->starred) { LF.printerr(n->name + " is not starred"); return; }
        n->starred = on;
    }
<<<<<<< HEAD
    void cmdPropgetSize(const std::string& a) {
=======
    void cmdProps(const string& a) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        FileNode* n = lookup(a);
        if (!n) { LF.printerr(a + " does not exist"); return; }
        if (!n->file) { LF.printerr("only files have properties"); return; }
        string e = extOf(n->name);
        LF.print_wline("name: " + n->name);
        LF.print_wline("extension: " + (e.empty() ? string("(none)") : "." + e));
        LF.print_wline("lines: " + LF.stringifynum(n->doc->tree.size()));
        LF.print_wline("size: " + LF.stringifynum(docBytegetSize(n->doc)) + " bytes");
        LF.print_wline("last modified: t=" + LF.stringifynum(n->doc->lastMod));
        LF.print_wline(string("starred: ") + (n->starred ? "yes" : "no"));
    }

    // ---------------------------------------------------------------- recycle bin
    static bool isAncestorOrSame(FileNode* anc, FileNode* n) {
        for (; n; n = n->parent) if (n == anc) return true;
        return false;
    }
    Doc* firstStaged(FileNode* n) {
        if (n->file) return n->doc->staged.size() ? n->doc : 0;
        for (int i = 0; i < n->child.size(); i++) { Doc* d = firstStaged(n->child[i]); if (d) return d; }
        return 0;
    }
    int countDocgetSize(FileNode* n) {
        if (n->file) return 1;
        int c = 0;
        for (int i = 0; i < n->child.size(); i++) c += countDocgetSize(n->child[i]);
        return c;
    }
    void binSubtree(FileNode* n) {                    // documents leave the graphs; paths leave the table
        if (n->file) { detachGrapgetHeight(n->doc); n->doc->inBin = true; }
        for (int i = 0; i < n->child.size(); i++) binSubtree(n->child[i]);
        paths.erase(n->path);
    }
    void cmdRm(const string& a) {
        FileNode* n = lookup(a);
        if (!n) { LF.printerr(a + " does not exist"); return; }
        if (n == root || isAncestorOrSame(n, cwd)) { LF.printerr("cannot remove the root or the current folder"); return; }
        Doc* bad = firstStaged(n);
        if (bad) { LF.printerr(bad->node->name + " has staged changes; save or discard first"); return; }
        BinItem* b = new BinItem;
        b->num = ++binCtr; b->node = n; b->origParent = n->parent->path; b->origName = n->name;
        binSubtree(n);
        FileNode* par = n->parent;
        for (int i = 0; i < par->child.size(); i++) if (par->child[i] == n) { par->child.removeAt(i); break; }
        n->parent = 0;
        bin.push(b);
        if (cur && cur->inBin) cur = 0;
        LF.print_wline("moved " + n->name + (n->file ? "" : "/") + " to the recycle bin as item " + LF.stringifynum(b->num));
    }
    void cmdBin() {
        if (bin.empty()) { LF.print_wline("the bin is empty"); return; }
        for (int i = 0; i < bin.size(); i++) {
            BinItem* b = bin[i];
<<<<<<< HEAD
            std::string s = LF.stringifynum(b->num) + " " + b->origName + (b->node->file ? "" : "/") + " from " + b->origParent;
            if (!b->node->file) s += " (" + LF.plural(countDocgetSize(b->node), "document") + ")";
=======
            string s = LF.stringifynum(b->num) + " " + b->origName + (b->node->file ? "" : "/") + " from " + b->origParent;
            if (!b->node->file) s += " (" + LF.plural(countDocs(b->node), "document") + ")";
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
            LF.print_wline(s);
        }
    }
    static string restoredName(const string& nm) {
        int k = nm.rfind('.');
        if (k < 0) return nm + "_restored";
        return nm.substr(0, k) + "_restored" + nm.substr(k);
    }
    void relink(FileNode* n) {                        // recompute paths below a re-attached node
        n->path = joinPatgetHeight(n->parent, n->name);
        paths.put(n->path, n);
        if (n->file) n->doc->inBin = false;
        for (int i = 0; i < n->child.size(); i++) relink(n->child[i]);
    }
    void collectDocgetSize(FileNode* n, DynamicArray<Doc*>& out) {
        if (n->file) out.push(n->doc);
        for (int i = 0; i < n->child.size(); i++) collectDocgetSize(n->child[i], out);
    }
    void cmdRestore(const string& a) {
        int k;
        if (!parseInt(a, k)) { LF.usage("restore <n>"); return; }
        int bi = -1;
        for (int i = 0; i < bin.size(); i++) if (bin[i]->num == k) bi = i;
        if (bi < 0) { LF.printerr("the bin has no item " + a); return; }
        BinItem* b = bin[bi];
        FileNode* node = b->node;
        FileNode** pp = paths.find(b->origParent);
        bool avail = pp && !(*pp)->file;
        FileNode* par = avail ? *pp : root;
        string nm = b->origName; bool taken = false;
        while (findKid(par, nm)) { taken = true; nm = restoredName(nm); }
        node->name = nm; node->parent = par; par->child.push(node);
        relink(node);
        string orig = b->origName, origPar = b->origParent;
        bin.removeAt(bi);
        delete b;
        string msg = "restored " + node->path;
        if (!avail && !taken) msg += " (its folder " + origPar + " is not available)";
        else if (!avail && taken) msg += " (its folder is not available; " + orig + " was taken)";
        else if (taken) msg += " (" + orig + " was taken)";
        LF.print_wline(msg);
        DynamicArray<Doc*> ds; collectDocgetSize(node, ds);
        stableSort(ds, [](Doc* x, Doc* y) { return x->id < y->id; });
        for (int i = 0; i < ds.size(); i++) rebuildGrapgetHeight(ds[i]);   // rescan saved text, re-resolve
        healAll();
    }
    void killSubtree(FileNode* n, int& cnt) {
        if (n->file && n->doc) { killDoc(n->doc); cnt++; }
        for (int i = 0; i < n->child.size(); i++) killSubtree(n->child[i], cnt);
        delete n;
    }
    void cmdEmptyBin() {
        if (bin.empty()) { LF.print_wline("the bin is empty"); return; }
        int items = bin.size(), freed = 0;
        for (int i = 0; i < bin.size(); i++) { killSubtree(bin[i]->node, freed); delete bin[i]; }
        bin.clear();
        LF.print_wline("emptied the bin: " + LF.plural(items, "item") + " deleted permanently, " + LF.plural(freed, "document") + " freed");
    }
    /// explorer.h end

    /// doc.h start
    // part_doc.h - (included inside struct Engine) documents, editing, staging, save, discard.

// ---------------------------------------------------------------- document lifecycle
    Doc* newDocRaw(FileNode* node) {
        Doc* d = new Doc;
        d->id = ++nextFile; d->node = node; d->lastMod = tick;
        node->doc = d;
        docs.push(d);
        docById.put(d->id, d);
        return d;
    }
    Doc* newDoc(FileNode* node) {                     // every new document starts with a root commit
        Doc* d = newDocRaw(node);
        CommitNode* c = newCommit(0, 0);
        c->refs = 1;
        d->head = c;
        return d;
    }
    void killDoc(Doc* d) {                         // permanent deletion (emptybin)
        index.purgeFile(d->id);
        if (d->head) release(d->head);
        docById.erase(d->id);
        for (int i = 0; i < docs.size(); i++) if (docs[i] == d) { docs.removeAt(i); break; }
        delete d;
    }

    // ---------------------------------------------------------------- applying operations to a tree
    static void applyFwd(LineTree& t, const Operation& o) {
        if (o.type == OP_INS) {
            AvlNode* a = o.anchor ? t.find(o.anchor) : 0;
            if (o.anchor && !a) a = t.last();
            t.insertAfter(a, o.id, o.newText, o.currentauthor);
        }
        else if (o.type == OP_DEL) {
            AvlNode* n = t.find(o.id);
            if (n) t.erase(n);
        }
        else {
            AvlNode* n = t.find(o.id);
            if (n) { n->text = o.newText; n->author = o.currentauthor; }
        }
    }
    static void applyInv(LineTree& t, const Operation& o) {
        if (o.type == OP_INS) {
            AvlNode* n = t.find(o.id);
            if (n) t.erase(n);
        }
        else if (o.type == OP_DEL) {
            AvlNode* a = o.anchor ? t.find(o.anchor) : 0;
            if (o.anchor && !a) a = t.last();
            t.insertAfter(a, o.id, o.oldText, o.originalauthor);
        }
        else {
            AvlNode* n = t.find(o.id);
            if (n) { n->text = o.oldText; n->author = o.originalauthor; }
        }
    }

    // ---------------------------------------------------------------- the "as <currentauthor> ..." commands
<<<<<<< HEAD
    void cmdAgetSize(DynamicArray<std::string>& t, const std::string& tail) {
=======
    void cmdAs(DynamicArray<string>& t, const string& tail) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        if (t.size() < 3) { LF.usage("as <currentauthor> add|insert|edit|delete|embed ..."); return; }
        const string& sub = t[2];
        const string& currentauthor = t[1];
        bool hasText = sub == "add" || sub == "insert" || sub == "edit";
        int need = sub == "add" ? 3 : (sub == "insert" || sub == "edit" || sub == "delete" || sub == "embed") ? 4 : -1;
        if (need < 0) { LF.usage("as <currentauthor> add|insert|edit|delete|embed ..."); return; }
        string us = sub == "add" ? "as <currentauthor> add \"text\"" : sub == "insert" ? "as <currentauthor> insert <n> \"text\"" :
            sub == "edit" ? "as <currentauthor> edit <n> \"text\"" : sub == "delete" ? "as <currentauthor> delete <n>" :
            "as <currentauthor> embed <name>";
        if (!hasText) { if (t.size() != need || !tail.empty()) { LF.usage(us); return; } }
        else if (t.size() < need || (t.size() == need && tail.empty())) { LF.usage(us); return; }
        if (!validAuthor(currentauthor)) { LF.printerr("invalid currentauthor \"" + currentauthor + "\""); return; }
        if (!cur) { LF.printerr("no document is open"); return; }
        Doc* d = cur;
        if (sub == "embed") { cmdEmbed(d, currentauthor, t[3]); return; }
        int n = 0;
        if (sub != "add" && !parseInt(t[3], n)) { LF.usage(us); return; }
        string text;
        if (hasText) {
            if (t.size() > need) { LF.printerr("text must be inside double quotes"); return; }
            if (!textArg(tail, text)) return;
        }
        int lines = d->tree.size();
        if (sub == "add" || sub == "insert") {
            int pos = sub == "add" ? lines + 1 : n;
            if (sub == "insert" && (n < 1 || n > lines + 1)) {
                LF.printerr("cannot insert at line " + LF.stringifynum(n) + " (the document has " + LF.stringifynum(lines) + " lines; use 1 to " + LF.stringifynum(lines + 1) + ")");
                return;
            }
            if (lines >= 5000) { LF.printerr("limit of 5000 lines per document reached"); return; }
            doInsert(d, pos, text, currentauthor);
            return;
        }
        if (n < 1 || n > lines) { LF.printerr("line " + LF.stringifynum(n) + " does not exist (the document has " + LF.stringifynum(lines) + " lines)"); return; }
        AvlNode* x = d->tree.select(n);
        if (sub == "edit") {
            Operation o; o.type = OP_EDIT; o.id = x->id; o.oldText = x->text; o.newText = text; o.originalauthor = x->author; o.currentauthor = currentauthor;
            x->text = text; x->author = currentauthor;
            d->staged.push(o);
            LF.print_wline("staged EditLine(" + LF.lid(o.id) + ")");
            warnText(n, text);
        }
        else {
            Operation o; o.type = OP_DEL; o.id = x->id; o.anchor = n > 1 ? d->tree.select(n - 1)->id : 0;
            o.oldText = x->text; o.originalauthor = x->author; o.currentauthor = currentauthor;
            d->tree.erase(x);
            d->staged.push(o);
            LF.print_wline("staged DeleteLine(" + LF.lid(o.id) + ")");
        }
    }
<<<<<<< HEAD
    void doInsert(Doc* d, int pos, const std::string& text, const std::string& currentauthor) {
        AvlNode* anchor = pos > 1 ? d->tree.select(pos - 1) : 0;
=======
    void doInsert(Doc* d, int pos, const string& text, const string& currentauthor) {
        LNode* anchor = pos > 1 ? d->tree.select(pos - 1) : 0;
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        unsigned long long id = ++nextLine;
        Operation o; o.type = OP_INS; o.id = id; o.anchor = anchor ? anchor->id : 0; o.newText = text; o.currentauthor = currentauthor;
        AvlNode* nn = d->tree.insertAfter(anchor, id, text, currentauthor);
        d->staged.push(o);
        LF.print_wline("staged InsertLine(" + LF.lid(id) + ")");
        warnText(d->tree.rank(nn), text);
    }
    void cmdEmbed(Doc* d, const string& currentauthor, const string& name) {
        if (!validRef(name)) { LF.printerr("invalid name \"" + name + "\""); return; }
        string text = "{{embed:" + name + "}}";
        if (len(text) > 200) { LF.printerr("line text is longer than 200 characters"); return; }
        if (d->tree.size() >= 5000) { LF.printerr("limit of 5000 lines per document reached"); return; }
        Doc* tg = docAt(absRef(d, name));
        string cyc;
        if (tg && wouldCycle(d, tg, cyc)) {
            LF.printerr("embed rejected, it would create a cycle");
            LF.print_wline("  " + cyc);
            return;
        }
        doInsert(d, d->tree.size() + 1, text, currentauthor);
    }

    // ---------------------------------------------------------------- show / authors / tac
    int blockedCount(Doc* d) {
        int c = 0;
<<<<<<< HEAD
        DynamicArray<std::string> tk;
        for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) {
=======
        DynamicArray<string> tk;
        for (LNode* x = d->tree.first(); x; x = LineTree::next(x)) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
            tokenize(x->text, tk);
            for (int i = 0; i < tk.size(); i++) if (blocked.find(tk[i])) { c++; break; }
        }
        return c;
    }
    void showDoc(Doc* d, int indent, bool top) {
        int n = 1;
<<<<<<< HEAD
        for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x), n++) {
            std::string pre(indent * 4, ' ');
            if (top) LF.print_wline(pre + LF.stringifynum(n) + " [" + x->author + "] " + x->text);
            else LF.print_wline(pre + "[" + x->author + "] " + x->text);
            DynamicArray<std::string> refs;
            scanRefgetSize(x->text, 1, refs);
=======
        for (LNode* x = d->tree.first(); x; x = LineTree::next(x), n++) {
            string pre(indent * 4, ' ');
            if (top) LF.print_wline(pre + LF.stringifynum(n) + " [" + x->author + "] " + x->text);
            else LF.print_wline(pre + "[" + x->author + "] " + x->text);
            DynamicArray<string> refs;
            scanRefs(x->text, 1, refs);
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
            for (int i = 0; i < refs.size(); i++) {
                Doc* t = docAt(absRef(d, refs[i]));
                if (!t || indent >= 8) continue;
                if (t->expanding) { LF.print_wline(string((indent + 1) * 4, ' ') + "[embed cycle skipped]"); continue; }
                t->expanding = true;
                showDoc(t, indent + 1, false);
                t->expanding = false;
            }
        }
    }
    void cmdShow() {
        if (!cur) { LF.printerr("no document is open"); return; }
        Doc* d = cur;
        d->expanding = true;
        showDoc(d, 0, true);
        d->expanding = false;
        LF.print_wline(d->node->name + " | head " + LF.cid(d->head->num) + " | " + LF.stringifynum(d->tree.size()) + " lines | staged " + LF.stringifynum(d->staged.size()) +
            " | links out " + LF.stringifynum(d->out[0].size()) + " | backlinks " + LF.stringifynum(d->in[0].size()) + " | blocked " + LF.stringifynum(blockedCount(d)));
    }
    void cmdAuthorgetSize() {
        if (!cur) { LF.printerr("no document is open"); return; }
<<<<<<< HEAD
        DynamicArray<std::string> names; DynamicArray<int> cnt;
        for (AvlNode* x = cur->tree.first(); x; x = LineTree::next(x)) {
=======
        DynamicArray<string> names; DynamicArray<int> cnt;
        for (LNode* x = cur->tree.first(); x; x = LineTree::next(x)) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
            int k = -1;
            for (int i = 0; i < names.size(); i++) if (names[i] == x->author) k = i;
            if (k < 0) { names.push(x->author); cnt.push(1); }
            else cnt[k]++;
        }
        for (int i = 0; i < names.size(); i++) LF.print_wline(names[i] + " " + LF.plural(cnt[i], "line"));
    }
    void cmdTac(const string& a) {
        Doc* d = resolveDoc(a);
        if (!d) return;
        Stack<AvlNode*> st;                          // push in order, pop = reverse order
        for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) st.push(x);
        while (!st.empty()) {
            AvlNode* x = st.pop();
            LF.print_wline(LF.stringifynum(d->tree.rank(x)) + " [" + x->author + "] " + x->text);
        }
    }

    // ---------------------------------------------------------------- save / discard
<<<<<<< HEAD
    void bloomOpgetSize(Bloom* b, CircularQueue<Operation>& ops) {
        DynamicArray<std::string> tk;
=======
    void bloomOps(Bloom* b, CircularQueue<Operation>& ops) {
        DynamicArray<string> tk;
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        for (int i = 0; i < ops.size(); i++) {
            Operation& o = ops.get(i);
            if (o.type == OP_DEL) continue;
            tokenize(o.newText, tk);
            for (int j = 0; j < tk.size(); j++) b->add(tk[j]);
        }
    }
    void cmdSave() {
        if (!cur) { LF.printerr("no document is open"); return; }
        Doc* d = cur;
        if (d->staged.size() == 0) { LF.print_wline("nothing to save"); return; }
<<<<<<< HEAD
        std::string cyc;
        if (!applyGraphOpgetSize(d, d->staged, cyc)) {   // embed check: one failure rejects the whole save
=======
        string cyc;
        if (!applyGraphOps(d, d->staged, cyc)) {   // embed check: one failure rejects the whole save
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
            LF.printerr("save rejected, it would create an embed cycle");
            LF.print_wline("  " + cyc);
            return;
        }
        indexOpgetSize(d, d->staged);
        CommitNode* c = newCommit(d->head, 0);
        int nops = d->staged.size();
        c->ops.takeFrom(d->staged);
        bloomOpgetSize(c->bloom, c->ops);
        setHead(d, c);
        d->lastMod = tick;
        LF.print_wline("saved " + LF.cid(c->num) + " (" + LF.plural(nops, "op") + ")");
    }
    void cmdDiscard() {
        if (!cur) { LF.printerr("no document is open"); return; }
        Doc* d = cur;
        int n = d->staged.size();
        if (n == 0) { LF.print_wline("nothing to discard"); return; }
        for (int i = n - 1; i >= 0; i--) applyInv(d->tree, d->staged.get(i));   // inverse ops, newest first
        d->staged.clear();
        LF.print_wline("discarded " + LF.plural(n, "staged op"));
    }
    /// doc.h end

    /// history.h start
    // part_history.h - (included inside struct Engine) commit DAG, log, view, fork, LCA, merge.

// ---------------------------------------------------------------- commits and reference counts
    CommitNode* newCommit(CommitNode* p1, CommitNode* p2) {
        CommitNode* c = new CommitNode;
        c->num = ++nextCommit; c->p1 = p1; c->p2 = p2; c->tick = tick;
        c->depth = p1 ? 1 + getMax(p1->depth, p2 ? p2->depth : 0) : 0;
        c->bloom = new Bloom(bloomM, bloomK);
        if (p1) c->bloom->copyFrom(*p1->bloom);       // starts from a copy of the parent's filter
        if (p2) c->bloom->orWith(*p2->bloom);         // a merge ORs both parents' filters
        if (p1) p1->refs++;
        if (p2) p2->refs++;
        commits.put(c->num, c);
        return c;
    }
    // a commit is freed when its count (children + heads) reaches 0; parents' counts then drop, cascading
    void release(CommitNode* c) {
        Stack<CommitNode*> s;
        s.push(c);
        while (!s.empty()) {
            CommitNode* x = s.pop();
            if (--x->refs > 0) continue;
            if (x->p1) s.push(x->p1);
            if (x->p2) s.push(x->p2);
            commits.erase(x->num);
            delete x;
        }
    }
    void setHead(Doc* d, CommitNode* c) {
        c->refs++;
        CommitNode* old = d->head;
        d->head = c;
        if (old) release(old);
    }

    // ---------------------------------------------------------------- stamping and LCA (Section 5.5)
    // marks every ancestor of h (through all parents) with a fresh stamp; which=0 uses markA, 1 markB
    int stamp(CommitNode* h, int which, DynamicArray<CommitNode*>* list) {
        int st = ++stampCtr;
        Stack<CommitNode*> s;
        s.push(h);
        while (!s.empty()) {
            CommitNode* c = s.pop();
            int& m = which ? c->markB : c->markA;
            if (m == st) continue;
            m = st;
            if (list) list->push(c);
            if (c->p1) s.push(c->p1);
            if (c->p2) s.push(c->p2);
        }
        return st;
    }
    // A's ancestors get markA == sa, B's get markB == sb; lca = deepest commit stamped by both
    void lcaOf(Doc* a, Doc* b, CommitNode*& lca, DynamicArray<CommitNode*>& la, DynamicArray<CommitNode*>& lb, int& sa, int& sb) {
        sa = stamp(a->head, 0, &la);
        sb = stamp(b->head, 1, &lb);
        lca = 0;
        for (int i = 0; i < la.size(); i++) {
            CommitNode* c = la[i];
            if (c->markB != sb) continue;
            if (!lca || c->depth > lca->depth || (c->depth == lca->depth && c->num < lca->num)) lca = c;
        }
    }
    // text at commit `head`: walk first parents, stack them, pop oldest-first and apply
    void replay(CommitNode* head, LineTree& t) {
        Stack<CommitNode*> s;
        for (CommitNode* c = head; c; c = c->p1) s.push(c);
        while (!s.empty()) {
            CommitNode* c = s.pop();
            for (int i = 0; i < c->ops.size(); i++) applyFwd(t, c->ops.get(i));
        }
    }

    void cmdLog() {
        if (!cur) { LF.printerr("no document is open"); return; }
        for (CommitNode* c = cur->head; c; c = c->p1) {
            string s = LF.cid(c->num) + " t=" + LF.stringifynum(c->tick) + " depth " + LF.stringifynum(c->depth);
            if (!c->p1) s += " root";
            else {
                s += " ops " + LF.stringifynum(c->ops.size());
                if (c->p2) s += " merges " + LF.cid(c->p2->num);
                DynamicArray<string> au;
                for (int i = 0; i < c->ops.size(); i++) if (!hasTok(au, c->ops.get(i).currentauthor)) au.push(c->ops.get(i).currentauthor);
                s += " authors ";
                for (int i = 0; i < au.size(); i++) s += (i ? ", " : "") + au[i];
            }
            LF.print_wline(s);
        }
    }
    void cmdView(const string& a) {
        if (!cur) { LF.printerr("no document is open"); return; }
        int k = 0;
        bool ok = len(a) > 1 && a[0] == 'c' && parseInt(a.substr(1), k);
        if (!ok) { LF.usage("view <commit>"); return; }
        CommitNode* found = 0;
        for (CommitNode* c = cur->head; c; c = c->p1) if (c->num == k) found = c;
        if (!found) { LF.printerr(a + " is not in the first-parent history of " + cur->node->name); return; }
        LineTree t;
        replay(found, t);
        LF.print_wline("view " + a + " (read-only, " + LF.plural(t.size(), "line") + ")");
        int n = 1;
        for (AvlNode* x = t.first(); x; x = LineTree::next(x), n++) LF.print_wline(LF.stringifynum(n) + " [" + x->author + "] " + x->text);
    }

    // ---------------------------------------------------------------- fork / common
    void cmdFork(const string& src, const string& nn) {
        Doc* s = resolveDoc(src);
        if (!s) return;
        if (s->staged.size()) { LF.printerr(s->node->name + " has staged changes; save or discard first"); return; }
        FileNode* par = s->node->parent;
        if (!nameOk(nn, par)) return;
        if (docLimit()) return;
        FileNode* node = mkNode(par, nn, true);
        Doc* d = newDocRaw(node);                  // new FileID, same folder
        d->tree.copyFrom(s->tree);                 // deep copy, same LineIDs
        d->head = s->head; s->head->refs++;        // shares the head commit
        for (int k = 0; k < 2; k++) {              // copies of the graph edges
            for (int i = 0; i < s->out[k].size(); i++) {
                Doc** t = docById.find(s->out[k][i].other);
                if (t) edgeAdd(d, *t, k, s->out[k][i].count);
            }
            for (int i = 0; i < s->unres[k].size(); i++) d->unres[k].push(s->unres[k][i]);
        }
        index.copyFile(s->id, d->id);              // copies of the index postings
        LF.print_wline("created " + nn + " (F" + LF.stringifynum(d->id) + ") as a fork of " + src + " at " + LF.cid(d->head->num));
        healAll();
    }
    void cmdCommon(const string& a, const string& b) {
        Doc* x = resolveDoc(a); if (!x) return;
        Doc* y = resolveDoc(b); if (!y) return;
        DynamicArray<CommitNode*> la, lb; CommitNode* lca; int sa, sb;
        lcaOf(x, y, lca, la, lb, sa, sb);
        if (!lca) { LF.printerr(a + " and " + b + " share no common ancestor"); return; }
        LF.print_wline("common ancestor: " + LF.cid(lca->num) + " (depth " + LF.stringifynum(lca->depth) + ")");
        for (int side = 0; side < 2; side++) {
            DynamicArray<CommitNode*>& L = side ? lb : la;
            DynamicArray<int> ids;
            for (int i = 0; i < L.size(); i++) if ((side ? L[i]->markA != sa : L[i]->markB != sb)) ids.push(L[i]->num);
            stableSort(ids, [](int p1, int p2) { return p1 > p2; });
            string s = (side ? b : a) + " is " + LF.plural(ids.size(), "commit") + " ahead";
            if (ids.size()) {
                s += " (";
                for (int i = 0; i < ids.size(); i++) s += (i ? ", " : "") + LF.cid((unsigned int)ids[i]);
                s += ")";
            }
            LF.print_wline(s);
        }
    }

    // ---------------------------------------------------------------- merge (Section 5.6)
    // asks keep/take/abort; remembered answers per LineID are reused. 0 keep, 1 take, 2 abort
    int resolveConflict(unsigned long long id, const string& kind, const string& curTxt, const string& incTxt, HashMap<unsigned long long, int, HId>& dec) {
        int* r = dec.find(id);
        if (r) return *r;
        LF.print_wline("conflict on " + LF.lid(id) + " (" + kind + ")");
        LF.print_wline("current : " + curTxt);
        LF.print_wline("incoming: " + incTxt);
        string prompt = "choose keep or take (or abort): ";
        for (;;) {
            LF.printt(prompt);
            string a;
            if (!readAnswer(a)) { LF.print_wline(""); return 2; }       // script ended: the merge is aborted
            int v = -1;
            if (a == "keep") v = 0; else if (a == "take") v = 1; else if (a == "abort") v = 2;
            if (v < 0) { prompt = "choose keep, take or abort: "; continue; }
            if (v < 2) dec.put(id, v);
            return v;
        }
    }
    void cmdMerge(const string& inName, const string& tgName) {
        Doc* in2 = resolveDoc(inName); if (!in2) return;
        Doc* tg = resolveDoc(tgName); if (!tg) return;
        if (in2 == tg) { LF.printerr("a document cannot be merged into itself"); return; }
        if (tg->staged.size()) { LF.printerr(tg->node->name + " has staged changes; save or discard first"); return; }
        if (in2->staged.size()) { LF.printerr(in2->node->name + " has staged changes; save or discard first"); return; }
        DynamicArray<CommitNode*> la, lb; CommitNode* lca; int sa, sb;
        lcaOf(tg, in2, lca, la, lb, sa, sb);          // markA = ancestors of target, markB = of incoming
        if (in2->head->markA == sa) { LF.print_wline("already up to date"); return; }
        if (!lca) { LF.printerr(inName + " and " + tgName + " share no common ancestor"); return; }

        // incoming ops: first-parent chain down to an ancestor of the target, replayed oldest-first
        Stack<CommitNode*> stk;
        for (CommitNode* c = in2->head; c && c->markA != sa; c = c->p1) stk.push(c);
        // target touched set: LineIDs edited/deleted on the target since the common history
        HashMap<unsigned long long, Touch, HId> touched;
        for (CommitNode* c = tg->head; c && c->markB != sb; c = c->p1) {
            for (int i = c->ops.size() - 1; i >= 0; i--) {
                Operation& o = c->ops.get(i);
                if (o.type == OP_INS || touched.find(o.id)) continue;
                Touch tc; tc.kind = o.type == OP_EDIT ? 1 : 2; tc.prev = o.anchor;
                touched.put(o.id, tc);
            }
        }
        LineTree work;                                 // working copy: abort simply frees it
        work.copyFrom(tg->tree);
        CircularQueue<Operation> applied;
        HashMap<unsigned long long, int, HId> dec;
        int nApp = 0, nSkip = 0, nKept = 0, nNote = 0;
        bool aborted = false;
        while (!stk.empty() && !aborted) {
            CommitNode* c = stk.pop();
            for (int i = 0; i < c->ops.size() && !aborted; i++) {
                Operation& o = c->ops.get(i);                 // iterated with get(i), never popped
                if (o.type == OP_INS) {
                    if (work.find(o.id)) { nSkip++; continue; }
                    unsigned long long anchorUsed = o.anchor; AvlNode* a = 0;
                    if (o.anchor) {
                        a = work.find(o.anchor);
                        if (!a) {
                            a = work.last(); anchorUsed = a ? a->id : 0; nNote++;
                            LF.print_wline("note: " + LF.lid(o.id) + " appended at the end because its anchor " + LF.lid(o.anchor) + " no longer exists");
                        }
                    }
                    AvlNode* nn = work.insertAfter(a, o.id, o.newText, o.currentauthor);
                    Operation r; r.type = OP_INS; r.id = o.id; r.anchor = anchorUsed; r.newText = o.newText; r.currentauthor = o.currentauthor;
                    applied.push(r); nApp++;
                    warnText(work.rank(nn), o.newText);
                }
                else if (o.type == OP_DEL) {
                    AvlNode* n = work.find(o.id);
                    if (!n) { nSkip++; continue; }
                    if (touched.find(o.id)) {
                        int ch = resolveConflict(o.id, "delete vs edit", "\"" + n->text + "\"", "(deleted)", dec);
                        if (ch == 2) { aborted = true; break; }
                        if (ch == 0) { nKept++; continue; }
                    }
                    int rk = work.rank(n);
                    Operation r; r.type = OP_DEL; r.id = o.id; r.anchor = rk > 1 ? work.select(rk - 1)->id : 0;
                    r.oldText = n->text; r.originalauthor = n->author; r.currentauthor = o.currentauthor;
                    work.erase(n);
                    applied.push(r); nApp++;
                }
                else {
                    AvlNode* n = work.find(o.id);
                    if (n && n->text == o.newText) { nSkip++; continue; }
                    Touch* tc = touched.find(o.id);
                    if (!n) {
                        if (!tc || tc->kind != 2) { nSkip++; continue; }
                        int ch = resolveConflict(o.id, "edit vs delete", "(deleted)", "\"" + o.newText + "\"", dec);
                        if (ch == 2) { aborted = true; break; }
                        if (ch == 0) { nKept++; continue; }
                        AvlNode* a = 0;                  // take: re-insert after the DeleteLine's prevLineID
                        if (tc->prev) { a = work.find(tc->prev); if (!a) a = work.last(); }
                        AvlNode* nn = work.insertAfter(a, o.id, o.newText, o.currentauthor);
                        Operation r; r.type = OP_INS; r.id = o.id; r.anchor = a ? a->id : 0; r.newText = o.newText; r.currentauthor = o.currentauthor;
                        applied.push(r); nApp++;
                        warnText(work.rank(nn), o.newText);
                        continue;
                    }
                    if (tc) {
                        int ch = resolveConflict(o.id, "edit vs edit", "\"" + n->text + "\"", "\"" + o.newText + "\"", dec);
                        if (ch == 2) { aborted = true; break; }
                        if (ch == 0) { nKept++; continue; }
                    }
                    Operation r; r.type = OP_EDIT; r.id = o.id; r.oldText = n->text; r.newText = o.newText;
                    r.originalauthor = n->author; r.currentauthor = o.currentauthor;
                    n->text = o.newText; n->author = o.currentauthor;
                    applied.push(r); nApp++;
                    warnText(work.rank(n), o.newText);
                }
            }
        }
        if (aborted) { LF.print_wline("merge aborted, nothing changed"); return; }
        if (work.size() > 5000) { LF.printerr("merge would exceed 5000 lines; nothing changed"); return; }
<<<<<<< HEAD
        std::string cyc;
        if (!applyGraphOpgetSize(tg, applied, cyc)) {
=======
        string cyc;
        if (!applyGraphOps(tg, applied, cyc)) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
            LF.printerr("merge rejected, it would create an embed cycle");
            LF.print_wline("  " + cyc);
            return;
        }
        indexOpgetSize(tg, applied);
        CommitNode* c = newCommit(tg->head, in2->head);    // parent1 = old target head, parent2 = incoming head
        c->ops.takeFrom(applied);
        bloomOpgetSize(c->bloom, c->ops);
        setHead(tg, c);
        tg->tree.swapWitgetHeight(work);
        tg->lastMod = tick;
        LF.print_wline("merged " + inName + " into " + tgName + " as " + LF.cid(c->num) + ": " + LF.stringifynum(nApp) + " applied, " + LF.stringifynum(nSkip) +
            " skipped, " + LF.stringifynum(nKept) + " kept, " + LF.stringifynum(nNote) + " noted");
    }
    /// history.h end

    /// search.h start
    // part_search.h - (included inside struct Engine) refs, graphs, index, search, similarity, blocklist.

// ---------------------------------------------------------------- [[link]] and {{embed:x}} scanning
    static bool validRef(const string& t) {
        if (t.empty()) return false;
        if (t[0] != '/') return validName(t);
        int i = 1;
        if (i >= len(t)) return false;
        while (i <= len(t)) {
            int j = t.find('/', i);
            if (j < 0) j = len(t);
            if (!validName(t.substr(i, j - i))) return false;
            i = j + 1;
        }
        return true;
    }
    string absRef(Doc* d, const string& t) {
        if (t[0] == '/') return t;
        string f = d->node->parent->path;
        return f == "/" ? "/" + t : f + "/" + t;
    }
    // kind 0: [[x]]   kind 1: {{embed:x}}; appends the targets exactly as written
<<<<<<< HEAD
    static void scanRefgetSize(const std::string& text, int kind, DynamicArray<std::string>& out) {
        std::string op = kind ? "{{embed:" : "[[", cl = kind ? "}}" : "]]";
=======
    static void scanRefs(const string& text, int kind, DynamicArray<string>& out) {
        string op = kind ? "{{embed:" : "[[", cl = kind ? "}}" : "]]";
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        int i = 0;
        for (;;) {
            int a = text.find(op, i);
            if (a < 0) break;
            int s = a + len(op);
            int e = text.find(cl, s);
            if (e < 0) break;
            string t = text.substr(s, e - s);
            if (validRef(t)) { out.push(t); i = e + 2; }
            else i = a + 1;
        }
    }

    // ---------------------------------------------------------------- graph primitives (k: 0 link, 1 embed)
    static Edge* findEdge(DynamicArray<Edge>& a, unsigned int other) {
        for (int i = 0; i < a.size(); i++) if (a[i].other == other) return &a[i];
        return 0;
    }
    static void dropEdge(DynamicArray<Edge>& a, unsigned int other) {
        for (int i = 0; i < a.size(); i++) if (a[i].other == other) { a.removeAt(i); return; }
    }
    static void bump(DynamicArray<Edge>& a, unsigned int other, int d) {
        Edge* e = findEdge(a, other);
        if (e) { e->count += d; if (e->count <= 0) dropEdge(a, other); }
        else if (d > 0) { Edge x; x.other = other; x.count = d; a.push(x); }
    }
    void edgeAdd(Doc* s, Doc* t, int k, int d) { bump(s->out[k], t->id, d); bump(t->in[k], s->id, d); }
    void unresAdd(Doc* s, int k, const string& path, int d) {
        DynamicArray<Unres>& a = s->unres[k];
        for (int i = 0; i < a.size(); i++)
            if (a[i].path == path) { a[i].count += d; if (a[i].count <= 0) a.removeAt(i); return; }
        if (d > 0) { Unres u; u.path = path; u.count = d; a.push(u); }
    }
    static int unresCount(Doc* s, int k, const string& path) {
        for (int i = 0; i < s->unres[k].size(); i++) if (s->unres[k][i].path == path) return s->unres[k][i].count;
        return 0;
    }

    // would adding the embed edge u -> v create a cycle? iterative DFS from v looking for u
    bool wouldCycle(Doc* u, Doc* v, string& cyc) {
        if (u == v) { cyc = dispName(u) + " -> " + dispName(v); return true; }
        int st = ++visitCtr;
        Stack<Doc*> s;
        v->visit = st; v->par = 0;
        s.push(v);
        bool found = false;
        while (!s.empty()) {
            Doc* x = s.pop();
            if (x == u) { found = true; break; }
            for (int i = x->out[1].size() - 1; i >= 0; i--) {
                Doc** y = docById.find(x->out[1][i].other);
                if (y && (*y)->visit != st) { (*y)->visit = st; (*y)->par = x; s.push(*y); }
            }
        }
        if (!found) return false;
        DynamicArray<Doc*> path;
        for (Doc* x = u; x; x = x->par) path.push(x);            // u ... v
        cyc = "";
        for (int i = path.size() - 1; i >= 0; i--) cyc += dispName(path[i]) + " -> ";
        cyc += dispName(v);
        return true;
    }
    // adds d (+/-) references from s to path. mode 0: no cycle check, 1: check and fail, 2: check, else leave unresolved.
    // *where reports what changed (1 = edge, 2 = unresolved list) so a rollback can undo it exactly.
    bool addRef(Doc* s, int k, const string& path, int d, string* cyc, int mode, int* where = 0) {
        Doc* t = docAt(path);
        int w = 0;
        if (d > 0) {
            if (t) {
                if (k == 1 && mode != 0 && !findEdge(s->out[k], t->id)) {
                    string c;
                    if (wouldCycle(s, t, c)) {
                        if (mode == 1) { if (cyc) *cyc = c; return false; }
                        unresAdd(s, k, path, d);
                        if (where) *where = 2;
                        return true;
                    }
                }
                edgeAdd(s, t, k, d); w = 1;
            }
            else { unresAdd(s, k, path, d); w = 2; }
        }
        else {
            if (t && findEdge(s->out[k], t->id)) { edgeAdd(s, t, k, d); w = 1; }
            else { unresAdd(s, k, path, d); w = 2; }
        }
        if (where) *where = w;
        return true;
    }
    static void addDelta(DynamicArray<Delta>& a, int k, const string& path, int d) {
        for (int i = 0; i < a.size(); i++) if (a[i].k == k && a[i].path == path) { a[i].d += d; return; }
        Delta x; x.k = k; x.path = path; x.d = d;
        a.push(x);
    }
<<<<<<< HEAD
    void textDeltagetSize(Doc* doc, const std::string& text, int sign, DynamicArray<Delta>& out) {
        for (int k = 0; k < 2; k++) {
            DynamicArray<std::string> r;
            scanRefgetSize(text, k, r);
=======
    void textDeltas(Doc* doc, const string& text, int sign, DynamicArray<Delta>& out) {
        for (int k = 0; k < 2; k++) {
            DynamicArray<string> r;
            scanRefs(text, k, r);
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
            for (int i = 0; i < r.size(); i++) addDelta(out, k, absRef(doc, r[i]), sign);
        }
    }
    // updates both graphs from saved ops; an embed cycle rejects everything and rolls back
<<<<<<< HEAD
    bool applyGraphOpgetSize(Doc* d, CircularQueue<Operation>& ops, std::string& cyc) {
=======
    bool applyGraphOps(Doc* d, CircularQueue<Operation>& ops, string& cyc) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        DynamicArray<Delta> ds;
        for (int i = 0; i < ops.size(); i++) {
            Operation& o = ops.get(i);
            if (o.type == OP_INS) textDeltagetSize(d, o.newText, 1, ds);
            else if (o.type == OP_DEL) textDeltagetSize(d, o.oldText, -1, ds);
            else { textDeltagetSize(d, o.oldText, -1, ds); textDeltagetSize(d, o.newText, 1, ds); }
        }
        DynamicArray<int> where;                          // where each delta landed, for an exact rollback
        for (int i = 0; i < ds.size(); i++) {
            int w = 0;
            if (ds[i].d != 0 && !addRef(d, ds[i].k, ds[i].path, ds[i].d, &cyc, 1, &w)) {
                for (int j = i - 1; j >= 0; j--) {
                    if (ds[j].d == 0) continue;
                    if (where[j] == 1) { Doc* t = docAt(ds[j].path); if (t) edgeAdd(d, t, ds[j].k, -ds[j].d); }
                    else unresAdd(d, ds[j].k, ds[j].path, -ds[j].d);
                }
                return false;
            }
            where.push(w);
        }
        return true;
    }
    void detachGrapgetHeight(Doc* d) {                     // document goes to the bin
        for (int k = 0; k < 2; k++) {
            for (int i = 0; i < d->in[k].size(); i++) {
                Doc** s = docById.find(d->in[k][i].other);
                if (!s) continue;
                dropEdge((*s)->out[k], d->id);
                unresAdd(*s, k, d->node->path, d->in[k][i].count);   // the link becomes unresolved
            }
            d->in[k].clear();
            for (int i = 0; i < d->out[k].size(); i++) {
                Doc** t = docById.find(d->out[k][i].other);
                if (t) dropEdge((*t)->in[k], d->id);
            }
            d->out[k].clear();
            d->unres[k].clear();
        }
    }
    void rebuildGrapgetHeight(Doc* d) {                    // rescans saved text (= working text when nothing is staged)
        for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x))
            for (int k = 0; k < 2; k++) {
<<<<<<< HEAD
                DynamicArray<std::string> r;
                scanRefgetSize(x->text, k, r);
=======
                DynamicArray<string> r;
                scanRefs(x->text, k, r);
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
                for (int i = 0; i < r.size(); i++) addRef(d, k, absRef(d, r[i]), 1, 0, k ? 2 : 0);
            }
    }
    // a document was created, forked or restored: matching unresolved entries become edges
    void healAll() {
        for (int di = 0; di < docs.size(); di++) {
            Doc* s = docs[di];
            if (s->inBin) continue;
            for (int k = 0; k < 2; k++) {
                for (int i = 0; i < s->unres[k].size();) {
                    Doc* t = docAt(s->unres[k][i].path);
                    string c;
                    if (t && !(k == 1 && wouldCycle(s, t, c))) {
                        edgeAdd(s, t, k, s->unres[k][i].count);
                        s->unres[k].removeAt(i);
                    }
                    else i++;
                }
            }
        }
    }

    // ---------------------------------------------------------------- index maintenance (saved text only)
    void idxAdd(Doc* d, unsigned long long line, const string& text) {
        DynamicArray<string> tk; distinctTok(text, tk);
        Posting p; p.file = d->id; p.line = line;
        for (int i = 0; i < tk.size(); i++) index.insert(tk[i], p);
    }
    void idxDel(Doc* d, unsigned long long line, const string& text) {
        DynamicArray<string> tk; distinctTok(text, tk);
        Posting p; p.file = d->id; p.line = line;
        for (int i = 0; i < tk.size(); i++) index.remove(tk[i], p);
    }
    void indexOpgetSize(Doc* d, CircularQueue<Operation>& ops) {
        for (int i = 0; i < ops.size(); i++) {
            Operation& o = ops.get(i);
            if (o.type == OP_INS) idxAdd(d, o.id, o.newText);
            else if (o.type == OP_DEL) idxDel(d, o.id, o.oldText);
            else {
                DynamicArray<string> a, b;
                distinctTok(o.oldText, a); distinctTok(o.newText, b);
                Posting p; p.file = d->id; p.line = o.id;
                for (int j = 0; j < a.size(); j++) if (!hasTok(b, a[j])) index.remove(a[j], p);
                for (int j = 0; j < b.size(); j++) if (!hasTok(a, b[j])) index.insert(b[j], p);
            }
        }
    }

    // ---------------------------------------------------------------- search
<<<<<<< HEAD
    void cmdSearcgetHeight(const std::string& arg) {
        std::string w = arg; bool prefix = false;
=======
    void cmdSearch(const string& arg) {
        string w = arg; bool prefix = false;
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
        if (!w.empty() && w[w.size() - 1] == '*') { prefix = true; w.erase(w.size() - 1); }
        bool good = !w.empty();
        for (int i = 0; i < len(w); i++) if (!isCharacter(w[i])) good = false;
        if (!good) { LF.printerr("search takes one word or a prefix ending in *"); return; }
        w = toLowercase(w);
        int live = 0, passed = 0;
        for (int i = 0; i < docs.size(); i++) {
            if (docs[i]->inBin) continue;
            live++;
            if (!prefix && docs[i]->head->bloom->test(w)) passed++;
        }
        DynamicArray<Posting> ps;
        if (prefix) {
            index.scanPrefix(w, ps);
            stableSort(ps, [](const Posting& a, const Posting& b) { return cmpPost(a, b) < 0; });
        }
        else {
            if (passed == 0) { LF.print_wline("no matches"); return; }
            const DynamicArray<Posting>* L = index.get(w);
            if (L) for (int i = 0; i < L->size(); i++) ps.push((*L)[i]);
        }
        int matches = 0, ndocs = 0; unsigned int lastDoc = 0;
        DynamicArray<string> out;
        for (int i = 0; i < ps.size(); i++) {
            if (i && cmpPost(ps[i], ps[i - 1]) == 0) continue;           // duplicates (prefix queries)
            Doc** dp = docById.find(ps[i].file);
            if (!dp || (*dp)->inBin) continue;
            Doc* d = *dp;
            if (!prefix && !d->head->bloom->test(w)) continue;
            AvlNode* n = d->tree.find(ps[i].line);
            if (!n) continue;                                            // e.g. a staged deletion
            out.push(dispName(d) + ":" + LF.stringifynum(d->tree.rank(n)) + " [" + n->author + "] " + n->text);
            matches++;
            if (d->id != lastDoc || ndocs == 0) { ndocs++; lastDoc = d->id; }
        }
        if (matches == 0) { LF.print_wline("no matches"); return; }
        for (int i = 0; i < out.size(); i++) LF.print_wline(out[i]);
        LF.print_wline(LF.stringifynum(matches) + (matches == 1 ? " match" : " matches") +
            " in " + LF.plural(ndocs, "document") + " (bloom: " +
            (prefix ? string("skipped for prefix queries") : LF.stringifynum(passed) + " of " + LF.stringifynum(live) + " documents passed") + ")");
    }

    // ---------------------------------------------------------------- link graph queries
    void cmdBacklinkgetSize() {
        if (!cur) { LF.printerr("no document is open"); return; }
        for (int i = 0; i < cur->in[0].size(); i++) {
            Doc** s = docById.find(cur->in[0][i].other);
            if (s) LF.print_wline(dispName(*s));
        }
    }
    void cmdRelated(const string& a) {
        int h;
        if (!parseInt(a, h) || h < 1) { LF.usage("related <h>"); return; }
        if (!cur) { LF.printerr("no document is open"); return; }
        int st = ++visitCtr;
        CircularQueue<Doc*> q; CircularQueue<int> dist;
        cur->visit = st;
        q.push(cur); dist.push(0);
        while (q.size()) {                         // breadth-first search along outgoing links
            Doc* x = q.pop(); int dx = dist.pop();
            if (dx >= h) continue;
            for (int i = 0; i < x->out[0].size(); i++) {
                Doc** y = docById.find(x->out[0][i].other);
                if (!y || (*y)->visit == st) continue;
                (*y)->visit = st;
                LF.print_wline(LF.stringifynum(dx + 1) + " " + dispName(*y));
                q.push(*y); dist.push(dx + 1);
            }
        }
    }
    void cmdBroken() {
        for (int i = 0; i < docs.size(); i++) {
            Doc* d = docs[i];
            if (d->inBin) continue;
            for (int k = 0; k < 2; k++)
                for (int j = 0; j < d->unres[k].size(); j++)
                    LF.print_wline(dispName(d) + " -> " + dispPatgetHeight(d->unres[k][j].path) + (k ? " (embed)" : " (link)"));
        }
    }
    void cmdOrphangetSize() {
        for (int i = 0; i < docs.size(); i++)
            if (!docs[i]->inBin && docs[i]->in[0].empty()) LF.print_wline(dispName(docs[i]));
    }

    // ---------------------------------------------------------------- similarity checker (Section 5.10)
    struct Sh { Doc* d; int n; Bloom* bf; HashMap<string, char, HStr>* set; DynamicArray<string>* list; };
    void cmdSimilar(DynamicArray<string>& t) {
        int k, pct = 80;
        if (!parseInt(t[1], k) || k < 1 || (t.size() > 2 && (!parseInt(t[2], pct) || pct > 100))) { LF.usage("similar <k> [percent]"); return; }
        DynamicArray<Sh> sh;
        for (int i = 0; i < docs.size(); i++) {
            Doc* d = docs[i];
            if (d->inBin) continue;
<<<<<<< HEAD
            DynamicArray<std::string> all, tk;
            for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) {
=======
            DynamicArray<string> all, tk;
            for (LNode* x = d->tree.first(); x; x = LineTree::next(x)) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
                tokenize(x->text, tk);
                for (int j = 0; j < tk.size(); j++) all.push(tk[j]);
            }
            if (all.size() < 3) continue;
            Sh s; s.d = d; s.set = new HashMap<string, char, HStr>; s.list = new DynamicArray<string>;
            for (int j = 0; j + 2 < all.size(); j++) {
                string g = all[j] + " " + all[j + 1] + " " + all[j + 2];
                if (!s.set->find(g)) { s.set->put(g, 1); s.list->push(g); }
            }
            s.n = s.list->size();
            s.bf = new Bloom((unsigned int)(10 * s.n), 7);
            for (int j = 0; j < s.n; j++) s.bf->add((*s.list)[j]);
            sh.push(s);
        }
        MinHeap heap(k);
        int visit = 0;
        for (int i = 0; i < sh.size(); i++)
            for (int j = i + 1; j < sh.size(); j++) {
                visit++;
                long ab, ba, eab, eba;
                pairCountgetSize(sh[i], sh[j], ab, ba, eab, eba);
                double est = pickFrac(ab, sh[i].n, ba, sh[j].n);
                if (est < pct / 100.0) continue;
                HeapItem it; it.score = est; it.visit = visit; it.arr = i; it.b = j;
                heap.offer(it);
            }
        if (heap.h.size() == 0) LF.print_wline("no pairs at or above " + LF.stringifynum(pct) + "%");
        else {
            DynamicArray<HeapItem> res;
            while (heap.h.size()) res.push(heap.popMin());
            LF.print_wline("rank A B bloom exact note");
            for (int r = res.size() - 1, rank = 1; r >= 0; r--, rank++) {
                Sh& A = sh[res[r].arr]; Sh& B = sh[res[r].b];
                long ab, ba, eab, eba;
                pairCountgetSize(A, B, ab, ba, eab, eba);
                long bn, bd, en, ed;
                pickPair(ab, A.n, ba, B.n, bn, bd);
                pickPair(eab, A.n, eba, B.n, en, ed);
                string line = LF.stringifynum(rank) + " " + dispName(A.d) + " " + dispName(B.d) + " " + LF.stringifynum(pctRound(bn, bd)) + "% " + LF.stringifynum(pctRound(en, ed)) + "%";
                DynamicArray<CommitNode*> la, lb; CommitNode* lca; int sa, sb;
                lcaOf(A.d, B.d, lca, la, lb, sa, sb);
                if (lca) line += " fork-related (LCA " + LF.cid(lca->num) + ")";
                LF.print_wline(line);
            }
        }
        for (int i = 0; i < sh.size(); i++) { delete sh[i].bf; delete sh[i].set; delete sh[i].list; }
    }
    // shingles of A present in B (bloom / exact) and vice versa
    void pairCountgetSize(Sh& A, Sh& B, long& ab, long& ba, long& eab, long& eba) {
        ab = ba = eab = eba = 0;
        for (int i = 0; i < A.n; i++) { if (B.bf->test((*A.list)[i])) ab++; if (B.set->find((*A.list)[i])) eab++; }
        for (int i = 0; i < B.n; i++) { if (A.bf->test((*B.list)[i])) ba++; if (A.set->find((*B.list)[i])) eba++; }
    }
    static void pickPair(long x1, long d1, long x2, long d2, long& n, long& d) {   // the larger fraction
        if (x1 * d2 >= x2 * d1) { n = x1; d = d1; }
        else { n = x2; d = d2; }
    }
    static double pickFrac(long x1, long d1, long x2, long d2) {
        long n, d;
        pickPair(x1, d1, x2, d2, n, d);
        return (double)n / (double)d;
    }

    // ---------------------------------------------------------------- blocklist (Section 5.11)
    bool blockedWordOk(const string& w) {
        if (w.empty()) return false;
        for (int i = 0; i < len(w); i++) if (!isCharacter(w[i])) return false;
        return true;
    }
    bool isBlockedTok(const string& tok) {            // counting filter in front of the exact set
        if (!bl.allPositive(tok)) { avoided++; return false; }
        return blocked.find(tok) != 0;
    }
    void warnText(int n, const string& text) {
        DynamicArray<string> tk, warned;
        tokenize(text, tk);
        for (int i = 0; i < tk.size(); i++)
            if (isBlockedTok(tk[i]) && !hasTok(warned, tk[i])) {
                warned.push(tk[i]);
                LF.print_wline("warning: line " + LF.stringifynum(n) + " contains blocked word \"" + tk[i] + "\"");
            }
    }
    void cmdBlock(const string& a) {
        string w = toLowercase(a);
        if (!blockedWordOk(w)) { LF.printerr("a blocked word may contain only letters and digits"); return; }
        if (blocked.find(w)) { LF.printerr(w + " is already blocked"); return; }
        blocked.put(w, 1);
        bl.inc(w);
        LF.print_wline("blocked " + w);
    }
    void cmdUnblock(const string& a) {
        string w = toLowercase(a);
        if (!blocked.find(w)) { LF.printerr(w + " is not blocked"); return; }
        blocked.erase(w);
        bl.dec(w);
        LF.print_wline("unblocked " + w);
    }
    void cmdBlocked() {
        DynamicArray<string> ws;
        for (int i = 0; i < blocked.nb; i++)
            for (HashMap<string, char, HStr>::Node* x = blocked.b[i]; x; x = x->next) ws.push(x->key);
        stableSort(ws, [](const string& a, const string& b) { return a < b; });
        for (int i = 0; i < ws.size(); i++) LF.print_wline(ws[i]);
        LF.print_wline("exact lookups avoided: " + LF.stringifynum(avoided));
    }

    // ---------------------------------------------------------------- false-positive experiment
    void cmdFptest(const string& kind, const string& ms, const string& ks, const string& ns) {
        int m, k, n;
        bool counting = kind == "counting";
        if ((kind != "bloom" && !counting) || !parseInt(ms, m) || !parseInt(ks, k) || !parseInt(ns, n) ||
            m < 1 || k < 1 || n < 0 || m > 20000000 || k > 64) {
            LF.usage("fptest <bloom|counting> <m> <k> <n>"); return;
        }
        int hits = 0, sat = 0;
        if (counting) {
            CountingBloom f((unsigned int)m, (unsigned int)k);
            for (int i = 0; i < n; i++) f.inc("w" + LF.stringifynum(i));
            for (int i = 0; i < 10000; i++) if (f.allPositive("x" + LF.stringifynum(i))) hits++;
            sat = f.saturated();
        }
        else {
            Bloom f((unsigned int)m, (unsigned int)k);
            for (int i = 0; i < n; i++) f.add("w" + LF.stringifynum(i));
            for (int i = 0; i < 10000; i++) if (f.test("x" + LF.stringifynum(i))) hits++;
        }
        double formula = pow(1.0 - exp(-(double)k * n / m), k) * 100.0;
        char b1[64], b2[64];
        snprintf(b1, sizeof b1, "%.2f%%", formula);
        snprintf(b2, sizeof b2, "%.2f%%", hits / 100.0);
        LF.print_wline("fptest " + kind + " m=" + LF.stringifynum(m) + " k=" + LF.stringifynum(k) + " n=" + LF.stringifynum(n));
        LF.print_wline(string("formula : ") + b1 + " (1 - e^(-kn/m))^k");
        LF.print_wline(string("measured : ") + b2 + " (" + LF.stringifynum(hits) + " of 10000 queries answered \"probably present\")");
        if (counting) LF.print_wline("counters saturated at 15: " + LF.stringifynum(sat));
    }

    /// search.h

    /// tools.h
    // part_tools.h - (included inside struct Engine) invariant checker and seeded fuzzer (Section 5.12).
    void finishCheck() {
        LF.print_wline("invariants: all ok (checked after " + LF.stringifynum(checkCount) + " commands)");
        checkOn = false; checkCount = 0;
    }
    void cmdCheck(const string& a) {
        if (a == "on") { checkOn = true; checkCount = 0; }
        else if (a == "off") finishCheck();
        else LF.usage("check on|off");
    }
    bool fail(const string& name, const string& detail) {
        cout << "INVARIANT FAILED: " << name << ": " << detail << "\n";   // always visible, even when quiet
        halted = true; checkOn = false;
        return false;
    }
    bool cycRec(Doc* d, int gray, int black) {
        d->visit = gray;
        for (int i = 0; i < d->out[1].size(); i++) {
            Doc** t = docById.find(d->out[1][i].other);
            if (!t) continue;
            if ((*t)->visit == gray) return true;
            if ((*t)->visit != black && cycRec(*t, gray, black)) return true;
        }
        d->visit = black;
        return false;
    }
    bool runCheck() {
        DynamicArray<LineTree*> sv; DynamicArray<char> owned;    // saved text of every document
        for (int i = 0; i < docs.size(); i++) {
            Doc* d = docs[i];
            if (d->staged.size() == 0) { sv.push(&d->tree); owned.push(0); }
            else { LineTree* t = new LineTree; replay(d->head, *t); sv.push(t); owned.push(1); }
        }
        bool ok = checkInner(sv);
        for (int i = 0; i < sv.size(); i++) if (owned[i]) delete sv[i];
        return ok;
    }
    bool checkInner(DynamicArray<LineTree*>& sv) {
        string why;
        // AVL trees and LineID maps
        for (int i = 0; i < docs.size(); i++) {
            if (!docs[i]->tree.verify(why)) {
                int k = why.find('|');
                return fail(why.substr(0, k), docs[i]->node->name + ", " + why.substr(k + 1));
            }
        }
        // commit DAG
        for (int i = 0; i < commits.nb; i++)
            for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next) x->val->chk = 0;
        for (int i = 0; i < commits.nb; i++)
            for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next) {
                CommitNode* c = x->val;
                int want = c->p1 ? 1 + getMax(c->p1->depth, c->p2 ? c->p2->depth : 0) : 0;
                if (c->depth != want) return fail("dag-depth", LF.cid(c->num) + " has depth " + LF.stringifynum(c->depth) + ", expected " + LF.stringifynum(want));
                if (c->p1) c->p1->chk++;
                if (c->p2) c->p2->chk++;
            }
        for (int i = 0; i < docs.size(); i++) {
            CommitNode** h = commits.find(docs[i]->head->num);
            if (!h || *h != docs[i]->head) return fail("dag-head", docs[i]->node->name + " head does not exist");
            docs[i]->head->chk++;
        }
        for (int i = 0; i < commits.nb; i++)
            for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next)
                if (x->val->refs != x->val->chk)
                    return fail("dag-refcount", LF.cid(x->val->num) + " has count " + LF.stringifynum(x->val->refs) + ", expected " + LF.stringifynum(x->val->chk));
        // B+ tree structure
        if (!index.verify(why)) return fail("bplus-structure", why);
        // index == tokens of saved text (both directions)
        for (int i = 0; i < docs.size(); i++) {
            Doc* d = docs[i];
<<<<<<< HEAD
            DynamicArray<std::string> tk;
            for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
=======
            DynamicArray<string> tk;
            for (LNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
                distinctTok(x->text, tk);
                for (int j = 0; j < tk.size(); j++) {
                    const DynamicArray<Posting>* L = index.get(tk[j]);
                    bool f = false;
                    if (L) for (int q = 0; q < L->size(); q++) if ((*L)[q].file == d->id && (*L)[q].line == x->id) f = true;
                    if (!f) return fail("index-missing", d->node->name + " " + LF.lid(x->id) + " lacks a posting for '" + tk[j] + "'");
                }
            }
        }
        for (BNode* l = index.firstLeaf(); l; l = l->next)
            for (int i = 0; i < l->nk; i++)
                for (int j = 0; j < l->post[i]->size(); j++) {
                    Posting& p = (*l->post[i])[j];
                    int di = -1;
                    for (int q = 0; q < docs.size(); q++) if (docs[q]->id == p.file) di = q;
                    if (di < 0) return fail("index-doc", "posting of '" + l->keys[i] + "' names a deleted document F" + LF.stringifynum(p.file));
                    AvlNode* n = sv[di]->find(p.line);
                    if (!n) return fail("index-line", "posting of '" + l->keys[i] + "' names " + LF.lid(p.line) + " which is not in " + docs[di]->node->name);
                    DynamicArray<string> tk; distinctTok(n->text, tk);
                    if (!hasTok(tk, l->keys[i])) return fail("index-token", LF.lid(p.line) + " does not contain '" + l->keys[i] + "'");
                }
        // Bloom filters: no false negatives
        for (int i = 0; i < docs.size(); i++) {
            if (docs[i]->inBin) continue;
<<<<<<< HEAD
            DynamicArray<std::string> tk;
            for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
=======
            DynamicArray<string> tk;
            for (LNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
                tokenize(x->text, tk);
                for (int j = 0; j < tk.size(); j++)
                    if (!docs[i]->head->bloom->test(tk[j])) return fail("bloom-false-negative", docs[i]->node->name + " head filter misses '" + tk[j] + "'");
            }
        }
        // link and embed graphs == graphs rebuilt from the saved text
        for (int i = 0; i < docs.size(); i++) {
            Doc* d = docs[i];
            for (int k = 0; k < 2; k++) {
                if (d->inBin) {
                    if (d->out[k].size() || d->in[k].size() || d->unres[k].size()) return fail("graph-bin", d->node->name + " is in the bin but has graph entries");
                    continue;
                }
                DynamicArray<Delta> ex;
                for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) textDeltagetSize(d, x->text, 1, ex);
                int entries = 0;
                for (int j = 0; j < ex.size(); j++) {
                    if (ex[j].k != k) continue;
                    entries++;
                    Doc* t = docAt(ex[j].path);
                    bool good = false;
                    if (t) {
                        Edge* e = findEdge(d->out[k], t->id);
                        if (e && e->count == ex[j].d) good = true;
                        else if (k == 1 && unresCount(d, k, ex[j].path) == ex[j].d) good = true;   // cycle-skipped embed
                    }
                    else good = unresCount(d, k, ex[j].path) == ex[j].d;
                    if (!good) return fail(k ? "embed-graph" : "link-graph", d->node->name + " -> " + ex[j].path + " differs from the rebuilt graph");
                }
                if (d->out[k].size() + d->unres[k].size() != entries) return fail(k ? "embed-graph" : "link-graph", d->node->name + " has entries that the saved text does not explain");
                for (int j = 0; j < d->out[k].size(); j++) {
                    Doc** t = docById.find(d->out[k][j].other);
                    Edge* r = t ? findEdge((*t)->in[k], d->id) : 0;
                    if (!t || (*t)->inBin || !r || r->count != d->out[k][j].count) return fail(k ? "embed-graph" : "link-graph", d->node->name + " outgoing edge has no matching backlink");
                }
                for (int j = 0; j < d->in[k].size(); j++) {
                    Doc** s = docById.find(d->in[k][j].other);
                    Edge* r = s ? findEdge((*s)->out[k], d->id) : 0;
                    if (!s || !r || r->count != d->in[k][j].count) return fail(k ? "embed-graph" : "link-graph", d->node->name + " backlink has no matching edge");
                }
            }
        }
        int gray = visitCtr + 1, black = visitCtr + 2;
        visitCtr += 2;
        for (int i = 0; i < docs.size(); i++)
            if (!docs[i]->inBin && docs[i]->visit != black && cycRec(docs[i], gray, black)) return fail("embed-cycle", "the embed graph has a cycle");
        // blocklist
        for (unsigned int i = 0; i < bl.m; i++) if (bl.c[i] > 15) return fail("blocklist-counter", "a counter is above 15");
        for (int i = 0; i < blocked.nb; i++)
            for (HashMap<string, char, HStr>::Node* x = blocked.b[i]; x; x = x->next)
                if (!bl.allPositive(x->key)) return fail("blocklist-counter", "blocked word '" + x->key + "' has a zero counter");
        return true;
    }

    /// tools.h
};

static int rnd(unsigned int& st, int n) {               // state = (state * 1103515245 + 12345) mod 2^31
    st = (unsigned int)(((unsigned long long)st * 1103515245ULL + 12345ULL) % 2147483648ULL);
    return ((st >> 8) % (unsigned int)n);
}
static string genLine(Engine& e, unsigned int& st) {
    bool temp; LogFuncs LF(temp);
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
    if (needDoc && !e.cur) return "open " + docn();
<<<<<<< HEAD
    std::string au = A[rnd(st, 3)]; //he
    int size = e.cur ? e.cur->tree.size() : 0;
=======
    string au = A[rnd(st, 3)]; //he
    int sz = e.cur ? e.cur->tree.size() : 0;
>>>>>>> 6e9653b56584825accaaedbee5497f4597868538
    if (r < 4) return "mkdir f" + LF.stringifynum(1 + rnd(st, 2));
    if (r < 8) { int x = rnd(st, 3); return x == 0 ? string("cd ..") : x == 1 ? string("cd /") : "cd f" + LF.stringifynum(1 + rnd(st, 2)); }
    if (r < 16) return "new " + docn();
    if (r < 23) return "open " + docn();
    if (r < 49) return "as " + au + " add " + text();
    if (r < 56) return "as " + au + " insert " + LF.stringifynum(1 + rnd(st, size + 1)) + " " + text();
    if (r < 63) return size ? "as " + au + " edit " + LF.stringifynum(1 + rnd(st, size)) + " " + text() : "as " + au + " add " + text();
    if (r < 69) return size ? "as " + au + " delete " + LF.stringifynum(1 + rnd(st, size)) : "as " + au + " add " + text();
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

// ---------------------------------------------------------------- seeded fuzzer
struct FuzzIn : Input {                        // answers merge prompts and records them
    unsigned int* st; ofstream* f;
    bool line(string& o) {
        o = (rnd(*st, 2) == 0) ? "keep" : "take";
        (*f) << o << "\n"; f->flush();
        return true;
    }
    bool isScript() { return false; }
};

void cmdFuzz(const string& ss, const string& cs) {
    bool temp; LogFuncs LF(temp);
    int seed, count;
    if (!parseInt(ss, seed) || !parseInt(cs, count)) { LF.usage("fuzz <seed> <count>"); return; }
    string fname = "fuzz_" + ss + ".txt";
    ofstream f(fname.c_str());
    if (!f) { LF.printerr("cannot write " + fname); return; }
    unsigned int st = (unsigned int)seed;
    Engine fe(BP_FUZZ_ORDER, true);                        // fresh engine, B+ tree order 3, output muted
    FuzzIn fi; fi.st = &st; fi.f = &f;
    fe.in = &fi;
    f << "check on\n";
    fe.exec("check on");
    int ran = 0;
    for (int i = 0; i < count && !fe.halted; i++) {
        string line = genLine(fe, st);
        f << line << "\n"; f.flush();          // written as generated, so a crash can be replayed
        fe.exec(line);
        ran++;
    }
    LF.print_wline("fuzz " + ss + ": " + LF.stringifynum(ran) + " commands run, written to " + fname);
    if (!fe.halted) LF.print_wline("invariants: all ok (checked after " + LF.stringifynum(fe.checkCount) + " commands)");
}