#include "engine.h"
#include "../basic structures/mergesort.h"
using namespace std;

/// complete 

/// only funcs left to humanise
/// ls, Restore
/// rest is done

Doc* Engine::getdoc(const string& absolutepath) {
	FileNode* n = files.getByAbsPath(absolutepath);
	return (n && n->file) ? n->doc : nullptr;
}

Doc* Engine::getdocfromrelative(const string& path) {
	FileNode* n = files.lookup(currdir->path, path);
	if (!n) {
		LF.printerr(path + " does not exist");
		return nullptr;
	}
	if (!n->file) {
		LF.printerr(path + " is a folder, not a document");
		return nullptr;
	}
	return n->doc;
}

FileNode* Engine::activedirectory() {
	return activedoc ? activedoc->node->parent : currdir;
}

string Engine::display(Doc* d) {
	return d->node->parent == activedirectory() ? d->node->name : d->node->path;
}

string Engine::display(const string& abs) {
	int slash = (int)abs.rfind('/');
	string folder = slash <= 0 ? string("/") : abs.substr(0, slash);
	return folder == activedirectory()->path ? abs.substr(slash + 1) : abs;
}

void Engine::cd(const string& path) {
	string fullpath;
	if (!files.normalize(currdir->path, path, fullpath)) {
		if (path == ".." && currdir == files.getRoot()) LF.printerr("already at the root");
		else LF.printerr(path + " does not exist");
		return;
	}
	FileNode* target = files.getByAbsPath(fullpath);
	if (!target) { LF.printerr(path + " does not exist"); return; }
	if (target->file) { LF.printerr(path + " is not a folder"); return; }
	currdir = target;
	activedoc = nullptr;
}

bool Engine::doclimitreached() {
	if (docs.size() >= docmax) {
		LF.printerr("limit of " + LF.stringifynum(docmax) + " documents reached");
		return true;
	}
	return false;
}

bool Engine::validfilename(const string& name, FileNode* par) {
	if (!validName(name)) {
		LF.printerr("invalid name \"" + name + "\"");
		return false;
	}
	if (files.findKid(par, name)) {
		LF.printerr(name + " already exists in " + par->path);
		return false;
	}
	return true;
}

void Engine::mkdir(const string& name) {
	if (!validfilename(name, currdir)) return;
	files.createNode(currdir, name, false);
}

void Engine::New(const string& name) {
	if (!validfilename(name, currdir)) return;
	if (doclimitreached()) return;
	FileNode* node = files.createNode(currdir, name, true);
	newDoc(node);
	LF.print_wline("created " + name + " (F" + LF.stringifynum(node->doc->id) + ")");
	healAll();
}

void Engine::open(const string& path) {
	Doc* d = getdocfromrelative(path);
	if (d) activedoc = d;
}

struct FileNodeLess {
	int sortkey;
	bool descending;
	FileNodeLess(int key, bool desc) : sortkey(key), descending(desc) {}
	bool operator()(FileNode* a, FileNode* b) const {
		return descending ? comparesizes(b, a, sortkey) < 0 : comparesizes(a, b, sortkey) < 0;
	}
};

static bool folderNameLess(FileNode* a, FileNode* b) {
	return lower(a->name) < lower(b->name);
}

void Engine::ls(DynamicArray<string>& args) {
	int sortkey = 0;
	bool descending = false;
	int i = 1, count = args.size();

	if (i < count) {
		const string& opt = args[i];
		if (opt == "name" || opt == "modified" || opt == "size" || opt == "ext") {
			//sortkey = opt == "name" ? 0 : opt == "modified" ? 1 : opt == "size" ? 2 : 3;
			if (opt == "name") sortkey = 0;
			else if (opt == "modified") sortkey = 1;
			else if (opt == "size") sortkey = 2;
			else sortkey = 3;
			i++;
			if (i < count && (args[i] == "asc" || args[i] == "desc")) {
				//	descending = (args[i] == "desc");
				if (args[i] == "desc") descending = true;
				else descending = false;
				i++;
			}
		}
		else if (opt == "asc" || opt == "desc") {
			//descending = (opt == "desc");
			if (opt == "desc") descending = true;
			else descending = false;
			i++;
		}
	}
	if (i < count) {
		LF.usage("ls [name|modified|size|ext] [asc|desc]");
		return;
	}

	DynamicArray<FileNode*> starred, folders, regular;
	for (int j = 0; j < currdir->child.size(); j++) {
		FileNode* kid = currdir->child[j];
		if (!kid->file) folders.push(kid);
		else if (kid->starred) starred.push(kid);
		else regular.push(kid);
	}
	FileNodeLess fileLess(sortkey, descending);
	stableSort(starred, fileLess);
	stableSort(regular, fileLess);
	stableSort(folders, folderNameLess);
	stableSort(folders, [&](FileNode* a, FileNode* b) { return lower(a->name) < lower(b->name); });

	for (int j = 0; j < starred.size(); j++) LF.print_wline(fileLine(starred[j]));
	for (int j = 0; j < folders.size(); j++) LF.print_wline(folders[j]->name + "/");
	for (int j = 0; j < regular.size(); j++) LF.print_wline(fileLine(regular[j]));
}


void Engine::star(const string& path, bool starOn) {
	FileNode* n = files.lookup(currdir->path, path);
	if (!n) {
		LF.printerr(path + " does not exist"); return; }
	if (!n->file) {
		LF.printerr("only files can be starred"); return; }
	if (starOn && n->starred) {
		LF.printerr(n->name + " is already starred"); return; }
	if (!starOn && !n->starred) {
		LF.printerr(n->name + " is not starred"); return; }
	n->starred = starOn;
}

void Engine::details(const string& path) {
	FileNode* n = files.lookup(currdir->path, path);
	if (!n) {
		LF.printerr(path + " does not exist"); return; }
	if (!n->file) {
		LF.printerr("only files have properties"); return; }
	string ext = getextension(n->name);
	LF.print_wline("name: " + n->name);
	LF.print_wline("extension: " + (ext.empty() ? string("(none)") : "." + ext));
	LF.print_wline("lines: " + LF.stringifynum(n->doc->tree.size()));
	LF.print_wline("size: " + LF.stringifynum(docsize(n->doc)) + " bytes");
	LF.print_wline("last modified: t=" + LF.stringifynum(n->doc->lastMod));
	LF.print_wline(string("starred: ") + (n->starred ? "yes" : "no"));
}

Doc* Engine::firstStaged(FileNode* n) {
	if (n->file) return n->doc->staged.size() ? n->doc : nullptr;
	int size = n->child.size();
	for (int i = 0; i < size; i++) {
		Doc* d = firstStaged(n->child[i]);
		if (d) return d;
	}
	return nullptr;
}

int Engine::doccount(FileNode* n) {
	if (n->file) return 1;
	int total = 0;
	for (int i = 0; i < n->child.size(); i++)
		total += doccount(n->child[i]);
	return total;
}

void Engine::deletesubtree(FileNode* n) {
	if (n->file) {
		docgraph.detachVertex(n->doc->id, n->doc->node->path);
		n->doc->inBin = true;
	}
	int size = n->child.size();
	for (int i = 0; i <size; i++)
		deletesubtree(n->child[i]);
	files.detachSubtree(n);
}

void Engine::rm(const string& path) {
	FileNode* n = files.lookup(currdir->path, path);
	if (!n) { LF.printerr(path + " does not exist"); return; }
	if (n == files.getRoot() || files.isAncestorOrSame(n, currdir)) {
		LF.printerr("cannot remove the root or the current folder");
		return;
	}
	Doc* stagedDoc = firstStaged(n);
	if (stagedDoc) {
		LF.printerr(stagedDoc->node->name + " has staged changes; save or discard first");
		return;
	}

	BinItem* item = allocate<BinItem>();
	item->num = ++binfilecount;
	item->node = n;
	item->origParent = n->parent->path;
	item->origName = n->name;

	deletesubtree(n);
	FileNode* parent = n->parent;
	for (int i = 0; i < parent->child.size(); i++) 
		if (parent->child[i] == n) {
			parent->child.removeAt(i); break; }
	n->parent = nullptr;
	bin.push(item);

	if (activedoc && activedoc->inBin) activedoc = nullptr;
	LF.print_wline("moved " + n->name + (n->file ? "" : "/") + " to the recycle bin as item " + LF.stringifynum(item->num));
}

void Engine::movetobin() {
	if (bin.empty()) {
		LF.print_wline("the bin is empty"); return; }
	for (int i = 0; i < bin.size(); i++) {
		BinItem* item = bin[i];
		string row = LF.stringifynum(item->num) + " " + item->origName +
			(item->node->file ? "" : "/") + " from " + item->origParent;
		if (!item->node->file) row += " (" + LF.plural(doccount(item->node), "document") + ")";
		LF.print_wline(row);
	}
}

void Engine::DFSstoredocs(FileNode* n, DynamicArray<Doc*>& out) {
	if (n->file)
		out.push(n->doc);
	for (int i = 0; i < n->child.size(); i++)
		DFSstoredocs(n->child[i], out);
}

string Engine::freeNameFor(FileNode* folder, const string& wanted) {
	string name = wanted;
	while (files.findKid(folder, name))
		name = restoredName(name);
	return name;
}

void Engine::restore(const string& numstr) {
	int id;
	if (!integerr(numstr, id)) { LF.usage("restore <n>"); return; }
	int idx = -1;
	for (int i = 0; i < bin.size(); i++) if (bin[i]->num == id) idx = i;
	if (idx < 0) { LF.printerr("the bin has no item " + numstr); return; }

	BinItem* item = bin[idx];
	FileNode* node = item->node;
	FileNode* origFolder = files.lookup(currdir->path, item->origParent);
	bool folderExists = origFolder && !origFolder->file;
	FileNode* targetFolder = folderExists ? origFolder : files.getRoot();

	string finalName = freeNameFor(targetFolder, item->origName);
	bool   renamed = (finalName != item->origName);

	string origName = item->origName;
	string origParent = item->origParent;

	node->name = finalName;
	node->parent = targetFolder;
	targetFolder->child.push(node);
	files.relinkPaths(node);

	//	string origName = item->origName, origParent = item->origParent;
	bin.removeAt(idx);
	deallocate(item);

	string msg = "restored " + node->path;
	if (!folderExists && !renamed) msg += " (its folder " + origParent + " is not available)";
	else if (!folderExists && renamed) msg += " (its folder is not available; " + origName + " was taken)";
	else if (renamed) msg += " (" + origName + " was taken)";
	LF.print_wline(msg);

	DynamicArray<Doc*> restoredDocs;
	DFSstoredocs(node, restoredDocs);
	stableSort(restoredDocs, [](Doc* a, Doc* b) { return a->id < b->id; });
	for (int i = 0; i < restoredDocs.size(); i++) rebuildGraph(restoredDocs[i]);
	healAll();
}

void Engine::killSubtree(FileNode* n, int& freedCount) {
	if (n->file && n->doc) {
		killDoc(n->doc); freedCount++;
	}
	for (int i = 0; i < n->child.size(); i++)
		killSubtree(n->child[i], freedCount);
	deallocate(n);
}

void Engine::EmptyBin() {
	if (bin.empty()) { LF.print_wline("the bin is empty"); return; }
	int items = bin.size(), freedDocs = 0;
	for (int i = 0; i < bin.size(); i++) {
		killSubtree(bin[i]->node, freedDocs);
		deallocate(bin[i]);
	}
	bin.clear();
	LF.print_wline("emptied the bin: " + LF.plural(items, "item") + " deleted permanently, " + LF.plural(freedDocs, "document") + " freed");
}
