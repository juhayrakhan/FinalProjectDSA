#pragma once
#include "dynamicarray.h"
#include "hash.h"
#include "../engine/tracker.h"
#include <string>
using namespace std;

struct Doc;

struct FileNode {                // N-ary directory tree node
	string name, path;
	bool file, starred;
	FileNode* parent;
	DynamicArray<FileNode*> child;
	Doc* doc;
	FileNode() : file(false), starred(false), parent(nullptr), doc(nullptr) {}
};

class FileTree {
	FileNode* root;
	HashMap<string, FileNode*, HStr> paths;     // absolute path -> live node (O(1) expected)

public:

	FileNode* getRoot() const { return root; }

	FileTree() {
		root = allocate<FileNode>();
		root->path = "/";
		paths.put("/", root);
	}

	~FileTree() {
		freeSubtree(root);
	}

	void freeSubtree(FileNode* n) {
		if (!n) return;
		for (int i = 0; i < n->child.size(); i++) {
			freeSubtree(n->child[i]);
		}
		deallocate(n);
	}

	string joinPath(FileNode* par, const string& name) {
		return par->path == "/" ? "/" + name : par->path + "/" + name;
	}

	FileNode* findKid(FileNode* par, const string& name) {
		for (int i = 0; i < par->child.size(); i++) {
			if (par->child[i]->name == name) return par->child[i];
		}
		return nullptr;
	}

	bool isAncestorOrSame(FileNode* anc, FileNode* n) {
		for (; n; n = n->parent) {
			if (n == anc) return true;
		}
		return false;
	}

	bool pushSegs(const string& s, DynamicArray<string>& seg, bool dots) {
		int i = 0;
		while (i <= (int)s.size()) {
			int j = (int)s.find('/', i);
			if (j < 0) j = (int)s.size();
			string piece = s.substr(i, j - i);
			i = j + 1;
			if (piece.empty() || piece == ".") continue;
			if (piece == ".." && dots) {
				if (seg.empty()) return false;
				seg.pop();
				continue;
			}
			seg.push(piece);
		}
		return true;
	}

	bool normalize(const string& cwdPath, const string& p, string& out) {
		DynamicArray<string> seg;
		bool abs = !p.empty() && p[0] == '/';
		if (!abs) pushSegs(cwdPath, seg, false);
		if (!pushSegs(p, seg, true)) return false;
		out = "";
		for (int i = 0; i < seg.size(); i++) out += "/" + seg[i];
		if (out.empty()) out = "/";
		return true;
	}

	FileNode* lookup(const string& cwdPath, const string& p) {
		string abs;
		if (!normalize(cwdPath, p, abs)) return nullptr;
		FileNode** x = paths.find(abs);
		return x ? *x : nullptr;
	}

	FileNode* getByAbsPath(const string& absPath) const {
		FileNode** x = paths.find(absPath);
		return x ? *x : nullptr;
	}

	FileNode* createNode(FileNode* par, const string& name, bool isFile) {
		FileNode* n = allocate<FileNode>();
		n->name = name;
		n->file = isFile;
		n->parent = par;
		n->path = joinPath(par, name);
		par->child.push(n);
		paths.put(n->path, n);
		return n;
	}

	void detachSubtree(FileNode* n) {
		for (int i = 0; i < n->child.size(); i++) {
			detachSubtree(n->child[i]);
		}
		paths.erase(n->path);
	}

	void attachSubtree(FileNode* n, FileNode* newParent, const string& newName) {
		n->name = newName;
		n->parent = newParent;
		newParent->child.push(n);
		relinkPaths(n);
	}

	void relinkPaths(FileNode* n) {
		n->path = joinPath(n->parent, n->name);
		paths.put(n->path, n);
		for (int i = 0; i < n->child.size(); i++) {
			relinkPaths(n->child[i]);
		}
	}

};
