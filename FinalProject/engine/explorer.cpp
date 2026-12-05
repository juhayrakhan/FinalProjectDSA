#include "engine.h"
#include "../basic structures/mergesort.h"
using namespace std;

bool Engine::validName(const string& s) {
	if (s.empty() || s.size() > 32) return false;
	for (int i = 0; i < s.size(); i++) {
		char c = s[i];
		if (!(isCharacter(c) || c == '.' || c == '_' || c == '-')) return false;
	}
	return true;
}

bool Engine::validAuthor(const string& s) {
	if (s.empty() || s.size() > 16) return false;
	for (int i = 0; i < s.size(); i++) if (!isCharacter(s[i])) return false;
	return true;
}

Doc* Engine::docAt(const string& abs) {
	FileNode* n = files.getByAbsPath(abs);
	return (n && n->file) ? n->doc : nullptr;
}

Doc* Engine::resolveDoc(const string& a) {
	FileNode* n = files.lookup(currdir->path,a);
	if (!n) { LF.printerr(a + " does not exist"); return 0; }
	if (!n->file) { LF.printerr(a + " is a folder, not a document"); return 0; }
	return n->doc;
}

FileNode* Engine::refFolder() { return activedoc ? activedoc->node->parent : currdir; }

string Engine::dispName(Doc* d) {                         	return d->node->parent == refFolder() ? d->node->name : d->node->path;
}

string Engine::dispPath(const string& abs) {                 	int k = abs.rfind('/');
	string folder = k <= 0 ? string("/") : abs.substr(0, k);
	return folder == refFolder()->path ? abs.substr(k + 1) : abs;
}

void Engine::Cd(const string& a) {
	string ab;
	if (!files.normalize(currdir->path, a, ab)) {
		if (a == ".." && currdir == files.getRoot()) LF.printerr("already at the root");
		else LF.printerr(a + " does not exist");
		return;
	}
	FileNode* x = files.getByAbsPath(ab);
	if (!x) { LF.printerr(a + " does not exist"); return; }
	if (x->file) { LF.printerr(a + " is not a folder"); return; }
	currdir = x;
	activedoc = 0;
}

bool Engine::docLimit() {
	if (docs.size() >= 50) { LF.printerr("limit of 50 documents reached"); return true; }
	return false;
}

bool Engine::nameOk(const string& name, FileNode* par) {
	if (!validName(name)) { LF.printerr("invalid name \"" + name + "\""); return false; }
	if (files.findKid(par, name)) { LF.printerr(name + " already exists in " + par->path); return false; }
	return true;
}

void Engine::Mkdir(const string& name) {
	if (!nameOk(name, currdir)) return;
	files.createNode(currdir, name, false);
}

void Engine::New(const string& name) {
	if (!nameOk(name, currdir)) return;
	if (docLimit()) return;
	FileNode* n = files.createNode(currdir, name, true);
	newDoc(n);
	LF.print_wline("created " + name + " (F" + LF.stringifynum(n->doc->id) + ")");
	healAll();
}

void Engine::Open(const string& a) {
	Doc* d = resolveDoc(a);
	if (d) activedoc = d;
}

string Engine::extOf(const string& n) { int k = n.rfind('.'); return k < 0 ? string("") : n.substr(k + 1); }

long Engine::docBytes(Doc* d) {
	long s = 0;
	for (AvlNode* x = d->tree.first(); x; x = AVLTree::next(x)) s += x->text.size() + 1;
	return s;
}

long Engine::keystringifynum(FileNode* f, int key) { return key == 1 ? (long)f->doc->lastMod : docBytes(f->doc); }

int Engine::keyCmp(FileNode* a, FileNode* b, int key) {
	if (key == 0 || key == 3) {
		string x = lower(key == 0 ? a->name : extOf(a->name)), y = lower(key == 0 ? b->name : extOf(b->name));
		return x < y ? -1 : (y < x ? 1 : 0);
	}
	long x = keystringifynum(a, key), y = keystringifynum(b, key);
	return x < y ? -1 : (y < x ? 1 : 0);
}

void Engine::Ls(DynamicArray<string>& t) {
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
	for (int j = 0; j < currdir->child.size(); j++) {
		FileNode* k = currdir->child[j];
		if (!k->file) fo.push(k); else if (k->starred) st.push(k); else fi.push(k);
	}
		auto fileLess = [&](FileNode* a, FileNode* b) { return desc ? keyCmp(b, a, key) < 0 : keyCmp(a, b, key) < 0; };
	stableSort(st, fileLess);
	stableSort(fi, fileLess);
	stableSort(fo, [&](FileNode* a, FileNode* b) { return lower(a->name) < lower(b->name); });
	for (int j = 0; j < st.size(); j++) LF.print_wline(fileLine(st[j]));
	for (int j = 0; j < fo.size(); j++) LF.print_wline(fo[j]->name + "/");
	for (int j = 0; j < fi.size(); j++) LF.print_wline(fileLine(fi[j]));
}

string Engine::fileLine(FileNode* f) {
	return string(f->starred ? "* " : "") + f->name + " " + LF.plural(f->doc->tree.size(), "line") + " " +
		LF.stringifynum(docBytes(f->doc)) + " B t=" + LF.stringifynum(f->doc->lastMod);
}

void Engine::Star(const string& a, bool on) {
	FileNode* n = files.lookup(currdir->path, a);
	if (!n) { LF.printerr(a + " does not exist"); return; }
	if (!n->file) { LF.printerr("only files can be starred"); return; }
	if (on && n->starred) { LF.printerr(n->name + " is already starred"); return; }
	if (!on && !n->starred) { LF.printerr(n->name + " is not starred"); return; }
	n->starred = on;
}

void Engine::Props(const string& a) {
	FileNode* n = files.lookup(currdir->path, a);
	if (!n) { LF.printerr(a + " does not exist"); return; }
	if (!n->file) { LF.printerr("only files have properties"); return; }
	string e = extOf(n->name);
	LF.print_wline("name: " + n->name);
	LF.print_wline("extension: " + (e.empty() ? string("(none)") : "." + e));
	LF.print_wline("lines: " + LF.stringifynum(n->doc->tree.size()));
	LF.print_wline("size: " + LF.stringifynum(docBytes(n->doc)) + " bytes");
	LF.print_wline("last modified: t=" + LF.stringifynum(n->doc->lastMod));
	LF.print_wline(string("starred: ") + (n->starred ? "yes" : "no"));
}

Doc* Engine::firstStaged(FileNode* n) {
	if (n->file) return n->doc->staged.size() ? n->doc : 0;
	for (int i = 0; i < n->child.size(); i++) { Doc* d = firstStaged(n->child[i]); if (d) return d; }
	return 0;
}

int Engine::countDocs(FileNode* n) {
	if (n->file) return 1;
	int c = 0;
	for (int i = 0; i < n->child.size(); i++) c += countDocs(n->child[i]);
	return c;
}

void Engine::binSubtree(FileNode* n) {
	if (n->file) {
		docgraph.detachVertex(n->doc->id, n->doc->node->path);
		n->doc->inBin = true;
	}
	for (int i = 0; i < n->child.size(); i++) binSubtree(n->child[i]);
	files.detachSubtree(n);
}

void Engine::Rm(const string& a) {
	FileNode* n = files.lookup(currdir->path, a);
	if (!n) { LF.printerr(a + " does not exist"); return; }
	if (n ==files.getRoot()|| files.isAncestorOrSame(n, currdir)) { LF.printerr("cannot remove the root or the current folder"); return; }
	Doc* bad = firstStaged(n);
	if (bad) { LF.printerr(bad->node->name + " has staged changes; save or discard first"); return; }
	BinItem* b = allocate<BinItem>();
	b->num = ++binCtr; b->node = n; b->origParent = n->parent->path; b->origName = n->name;
	binSubtree(n);
	FileNode* par = n->parent;
	for (int i = 0; i < par->child.size(); i++) if (par->child[i] == n) { par->child.removeAt(i); break; }
	n->parent = 0;
	bin.push(b);
	if (activedoc && activedoc->inBin) activedoc = 0;
	LF.print_wline("moved " + n->name + (n->file ? "" : "/") + " to the recycle bin as item " + LF.stringifynum(b->num));
}

void Engine::Bin() {
	if (bin.empty()) { LF.print_wline("the bin is empty"); return; }
	for (int i = 0; i < bin.size(); i++) {
		BinItem* b = bin[i];
		string s = LF.stringifynum(b->num) + " " + b->origName + (b->node->file ? "" : "/") + " from " + b->origParent;
		if (!b->node->file) s += " (" + LF.plural(countDocs(b->node), "document") + ")";
		LF.print_wline(s);
	}
}

string Engine::restoredName(const string& nm) {
	int k = nm.rfind('.');
	if (k < 0) return nm + "_restored";
	return nm.substr(0, k) + "_restored" + nm.substr(k);
}

void Engine::collectDocs(FileNode* n, DynamicArray<Doc*>& out) {
	if (n->file) out.push(n->doc);
	for (int i = 0; i < n->child.size(); i++) collectDocs(n->child[i], out);
}

void Engine::Restore(const string& a) {
	int k;
	if (!integerr(a, k)) { LF.usage("restore <n>"); return; }
	int bi = -1;
	for (int i = 0; i < bin.size(); i++) if (bin[i]->num == k) bi = i;
	if (bi < 0) { LF.printerr("the bin has no item " + a); return; }
	BinItem* b = bin[bi];
	FileNode* node = b->node;
	FileNode* pp = files.lookup(currdir->path, b->origParent);
	bool avail = pp && !pp->file;
	FileNode* par = avail ? pp : files.getRoot();
	string nm = b->origName; bool taken = false;
	while (files.findKid(par, nm)) { taken = true; nm = restoredName(nm); }
	node->name = nm; node->parent = par; par->child.push(node);
	files.relinkPaths(node);
	string orig = b->origName, origPar = b->origParent;
	bin.removeAt(bi);
	deallocate(b);
	string msg = "restored " + node->path;
	if (!avail && !taken) msg += " (its folder " + origPar + " is not available)";
	else if (!avail && taken) msg += " (its folder is not available; " + orig + " was taken)";
	else if (taken) msg += " (" + orig + " was taken)";
	LF.print_wline(msg);
	DynamicArray<Doc*> ds; collectDocs(node, ds);
	stableSort(ds, [](Doc* x, Doc* y) { return x->id < y->id; });
	for (int i = 0; i < ds.size(); i++) rebuildGraph(ds[i]);   	healAll();
}

void Engine::killSubtree(FileNode* n, int& cnt) {
	if (n->file && n->doc) { killDoc(n->doc); cnt++; }
	for (int i = 0; i < n->child.size(); i++) killSubtree(n->child[i], cnt);
	deallocate(n);
}

void Engine::EmptyBin() {
	if (bin.empty()) { LF.print_wline("the bin is empty"); return; }
	int items = bin.size(), freed = 0;
	for (int i = 0; i < bin.size(); i++) { killSubtree(bin[i]->node, freed); deallocate(bin[i]); }
	bin.clear();
	LF.print_wline("emptied the bin: " + LF.plural(items, "item") + " deleted permanently, " + LF.plural(freed, "document") + " freed");
}
