#include "engine.h"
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

string Engine::joinPath(FileNode* par, const string& name) { return par->path == "/" ? "/" + name : par->path + "/" + name; }

FileNode* Engine::findKid(FileNode* par, const string& name) {
	for (int i = 0; i < par->child.size(); i++) if (par->child[i]->name == name) return par->child[i];
	return 0;
}

FileNode* Engine::mkNode(FileNode* par, const string& name, bool file) {
	FileNode* n = allocate<FileNode>();
	n->name = name; n->file = file; n->parent = par; n->path = joinPath(par, name);
	par->child.push(n);
	paths.put(n->path, n);
	return n;
}

bool Engine::pushSegs(const string& s, DynamicArray<string>& seg, bool dots) {
	int i = 0;
	while (i <= s.size()) {
		int j = s.find('/', i);
		if (j < 0) j = s.size();
		string piece = s.substr(i, j - i);
		i = j + 1;
		if (piece.empty() || piece == ".") continue;
		if (piece == ".." && dots) { if (seg.empty()) return false; seg.pop(); continue; }
		seg.push(piece);
	}
	return true;
}

bool Engine::norm(const string& p, string& out) {            	DynamicArray<string> seg;
	bool abs = !p.empty() && p[0] == '/';
	if (!abs) pushSegs(cwd->path, seg, false);
	if (!pushSegs(p, seg, true)) return false;
	out = "";
	for (int i = 0; i < seg.size(); i++) out += "/" + seg[i];
	if (out.empty()) out = "/";
	return true;
}

FileNode* Engine::lookup(const string& p) {                  	string a;
	if (!norm(p, a)) return 0;
	FileNode** x = paths.find(a);
	return x ? *x : 0;
}

Doc* Engine::docAt(const string& abs) {                   	FileNode** x = paths.find(abs);
	return (x && (*x)->file) ? (*x)->doc : 0;
}

Doc* Engine::resolveDoc(const string& a) {
	FileNode* n = lookup(a);
	if (!n) { LF.printerr(a + " does not exist"); return 0; }
	if (!n->file) { LF.printerr(a + " is a folder, not a document"); return 0; }
	return n->doc;
}

FileNode* Engine::refFolder() { return cur ? cur->node->parent : cwd; }

string Engine::dispName(Doc* d) {                         	return d->node->parent == refFolder() ? d->node->name : d->node->path;
}

string Engine::dispPath(const string& abs) {                 	int k = abs.rfind('/');
	string folder = k <= 0 ? string("/") : abs.substr(0, k);
	return folder == refFolder()->path ? abs.substr(k + 1) : abs;
}

void Engine::cmdCd(const string& a) {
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
	cur = 0;                                   }

bool Engine::docLimit() {
	if (docs.size() >= 50) { LF.printerr("limit of 50 documents reached"); return true; }
	return false;
}

bool Engine::nameOk(const string& name, FileNode* par) {
	if (!validName(name)) { LF.printerr("invalid name \"" + name + "\""); return false; }
	if (findKid(par, name)) { LF.printerr(name + " already exists in " + par->path); return false; }
	return true;
}

void Engine::cmdMkdir(const string& name) {
	if (!nameOk(name, cwd)) return;
	mkNode(cwd, name, false);
}

void Engine::cmdNew(const string& name) {
	if (!nameOk(name, cwd)) return;
	if (docLimit()) return;
	FileNode* n = mkNode(cwd, name, true);
	newDoc(n);
	LF.print_wline("created " + name + " (F" + LF.stringifynum(n->doc->id) + ")");
	healAll();
}

void Engine::cmdOpen(const string& a) {
	Doc* d = resolveDoc(a);
	if (d) cur = d;
}

string Engine::extOf(const string& n) { int k = n.rfind('.'); return k < 0 ? string("") : n.substr(k + 1); }

long Engine::docBytes(Doc* d) {
	long s = 0;
	for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) s += x->text.size() + 1;
	return s;
}

long Engine::keystringifynum(FileNode* f, int key) { return key == 1 ? (long)f->doc->lastMod : docBytes(f->doc); }

int Engine::keyCmp(FileNode* a, FileNode* b, int key) {
	if (key == 0 || key == 3) {
		string x = toLowercase(key == 0 ? a->name : extOf(a->name)), y = toLowercase(key == 0 ? b->name : extOf(b->name));
		return x < y ? -1 : (y < x ? 1 : 0);
	}
	long x = keystringifynum(a, key), y = keystringifynum(b, key);
	return x < y ? -1 : (y < x ? 1 : 0);
}

void Engine::cmdLs(DynamicArray<string>& t) {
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
		auto fileLess = [&](FileNode* a, FileNode* b) { return desc ? keyCmp(b, a, key) < 0 : keyCmp(a, b, key) < 0; };
	stableSort(st, fileLess);
	stableSort(fi, fileLess);
	stableSort(fo, [&](FileNode* a, FileNode* b) { return toLowercase(a->name) < toLowercase(b->name); });
	for (int j = 0; j < st.size(); j++) LF.print_wline(fileLine(st[j]));
	for (int j = 0; j < fo.size(); j++) LF.print_wline(fo[j]->name + "/");
	for (int j = 0; j < fi.size(); j++) LF.print_wline(fileLine(fi[j]));
}

string Engine::fileLine(FileNode* f) {
	return string(f->starred ? "* " : "") + f->name + " " + LF.plural(f->doc->tree.size(), "line") + " " +
		LF.stringifynum(docBytes(f->doc)) + " B t=" + LF.stringifynum(f->doc->lastMod);
}

void Engine::cmdStar(const string& a, bool on) {
	FileNode* n = lookup(a);
	if (!n) { LF.printerr(a + " does not exist"); return; }
	if (!n->file) { LF.printerr("only files can be starred"); return; }
	if (on && n->starred) { LF.printerr(n->name + " is already starred"); return; }
	if (!on && !n->starred) { LF.printerr(n->name + " is not starred"); return; }
	n->starred = on;
}

void Engine::cmdProps(const string& a) {
	FileNode* n = lookup(a);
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

bool Engine::isAncestorOrSame(FileNode* anc, FileNode* n) {
	for (; n; n = n->parent) if (n == anc) return true;
	return false;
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

void Engine::binSubtree(FileNode* n) {                    	if (n->file) { detachGraph(n->doc); n->doc->inBin = true; }
	for (int i = 0; i < n->child.size(); i++) binSubtree(n->child[i]);
	paths.erase(n->path);
}

void Engine::cmdRm(const string& a) {
	FileNode* n = lookup(a);
	if (!n) { LF.printerr(a + " does not exist"); return; }
	if (n == root || isAncestorOrSame(n, cwd)) { LF.printerr("cannot remove the root or the current folder"); return; }
	Doc* bad = firstStaged(n);
	if (bad) { LF.printerr(bad->node->name + " has staged changes; save or discard first"); return; }
	BinItem* b = allocate<BinItem>();
	b->num = ++binCtr; b->node = n; b->origParent = n->parent->path; b->origName = n->name;
	binSubtree(n);
	FileNode* par = n->parent;
	for (int i = 0; i < par->child.size(); i++) if (par->child[i] == n) { par->child.removeAt(i); break; }
	n->parent = 0;
	bin.push(b);
	if (cur && cur->inBin) cur = 0;
	LF.print_wline("moved " + n->name + (n->file ? "" : "/") + " to the recycle bin as item " + LF.stringifynum(b->num));
}

void Engine::cmdBin() {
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

void Engine::relink(FileNode* n) {                        	n->path = joinPath(n->parent, n->name);
	paths.put(n->path, n);
	if (n->file) n->doc->inBin = false;
	for (int i = 0; i < n->child.size(); i++) relink(n->child[i]);
}

void Engine::collectDocs(FileNode* n, DynamicArray<Doc*>& out) {
	if (n->file) out.push(n->doc);
	for (int i = 0; i < n->child.size(); i++) collectDocs(n->child[i], out);
}

void Engine::cmdRestore(const string& a) {
	int k;
	if (!integerr(a, k)) { LF.usage("restore <n>"); return; }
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

void Engine::cmdEmptyBin() {
	if (bin.empty()) { LF.print_wline("the bin is empty"); return; }
	int items = bin.size(), freed = 0;
	for (int i = 0; i < bin.size(); i++) { killSubtree(bin[i]->node, freed); deallocate(bin[i]); }
	bin.clear();
	LF.print_wline("emptied the bin: " + LF.plural(items, "item") + " deleted permanently, " + LF.plural(freed, "document") + " freed");
}
