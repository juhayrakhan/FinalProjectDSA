#include "engine.h"
using namespace std;

void Engine::finishCheck() {
	LF.print_wline("invariants: all ok (checked after " + LF.stringifynum(checkCount) + " commands)");
	checkOn = false; checkCount = 0;
}

void Engine::Check(const string& a) {
	if (a == "on") { checkOn = true; checkCount = 0; }
	else if (a == "off") finishCheck();
	else LF.usage("check on|off");
}

bool Engine::fail(const string& name, const string& detail) {
	cout << "INVARIANT FAILED: " << name << ": " << detail << "\n";   		halted = true; checkOn = false;
	return false;
}

bool Engine::runCheck() {
	DynamicArray<AVLTree*> sv; DynamicArray<char> owned;    		for (int i = 0; i < docs.size(); i++) {
		Doc* d = docs[i];
		if (d->staged.size() == 0) { sv.push(&d->tree); owned.push(0); }
		else { AVLTree* t = allocate<AVLTree>(); dag.replay(d->head, *t); sv.push(t); owned.push(1); }
	}
	bool ok = checkInner(sv);
	for (int i = 0; i < sv.size(); i++) if (owned[i]) deallocate(sv[i]);
	return ok;
}
bool Engine::checkInner(DynamicArray<AVLTree*>& sv) {
	string why;
	for (int i = 0; i < docs.size(); i++) {
		if (!docs[i]->tree.verify(why)) {
			int k = why.find('|');
			return fail(why.substr(0, k), docs[i]->node->name + ", " + why.substr(k + 1));
		}
	}
	string fn, fd;
	dag.resetCheckCounts();
	if (!dag.verifyStructure(LF, fn, fd)) return fail(fn, fd);
	for (int i = 0; i < docs.size(); i++) {
		if (dag.find(docs[i]->head->num) != docs[i]->head)
			return fail("dag-head", docs[i]->node->name + " head does not exist");
		docs[i]->head->chk++;
	}
	if (!dag.verifyRefCounts(LF, fn, fd)) return fail(fn, fd);
	if(!index.verify(why)) return fail("bplus-structure", why);
	for (int i = 0; i < docs.size(); i++) {
		Doc* d = docs[i];
		DynamicArray<string> tk;
		for (AvlNode* x = sv[i]->first(); x; x = AVLTree::next(x)) {
			uniquewords(x->text, tk);
			for (int j = 0; j < tk.size(); j++) {
				DynamicArray<Posting>* L = index.get(tk[j]);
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
				DynamicArray<string> tk; uniquewords(n->text, tk);
				if (!exists(tk, l->keys[i])) return fail("index-token", LF.lid(p.line) + " does not contain '" + l->keys[i] + "'");
			}
	for (int i = 0; i < docs.size(); i++) {
		if (docs[i]->inBin) continue;
		DynamicArray<string> tk;
		for (AvlNode* x = sv[i]->first(); x; x = AVLTree::next(x)) {
			cleanstring(x->text, tk);
			for (int j = 0; j < tk.size(); j++)
				if (!docs[i]->head->bloom->test(tk[j])) return fail("bloom-false-negative", docs[i]->node->name + " head filter misses '" + tk[j] + "'");
		}
	}

	// <--- STEP 7 STARTS HERE --->
	DynamicArray<unsigned int> liveIds;
	for (int i = 0; i < docs.size(); i++) {
		Doc* d = docs[i];
		GraphNode* gn = docgraph.get(d->id);
		if (!gn) return fail("graph-vertex", d->node->name + " missing from graph");
		if (!d->inBin) liveIds.push(d->id);
		for (int k = 0; k < 2; k++) {
			if (d->inBin) {
				if (gn->out[k].size() || gn->in[k].size() || gn->unres[k].size())
					return fail("graph-bin", d->node->name + " is in the bin but has graph entries");
				continue;
			}
			DynamicArray<Delta> ex;
			for (AvlNode* x = sv[i]->first(); x; x = AVLTree::next(x)) textDeltas(d, x->text, 1, ex);
			int entries = 0;
			for (int j = 0; j < ex.size(); j++) {
				if (ex[j].k != k) continue;
				entries++;
				Doc* t = docAt(ex[j].path);
				bool good = false;
				if (t) {
					if (docgraph.hasEdge(d->id, t->id, k)) {
						for (int e = 0; e < gn->out[k].size(); e++)
							if (gn->out[k][e].other == t->id && gn->out[k][e].count == ex[j].d) good = true;
					}
					else if (k == 1 && docgraph.unresolvedCount(d->id, k, ex[j].path) == ex[j].d) good = true;
				}
				else good = docgraph.unresolvedCount(d->id, k, ex[j].path) == ex[j].d;
				if (!good) return fail(k ? "embed-graph" : "link-graph", d->node->name + " -> " + ex[j].path + " differs from the rebuilt graph");
			}
			if (gn->out[k].size() + gn->unres[k].size() != entries)
				return fail(k ? "embed-graph" : "link-graph", d->node->name + " has entries that the saved text does not explain");
		}
	}
	if (docgraph.hasAnyCycle(liveIds)) return fail("embed-cycle", "the embed graph has a cycle");
	// <--- STEP 7 ENDS HERE --->

	for (unsigned int i = 0; i < bl.m; i++) if (bl.c[i] > 15) return fail("blocklist-counter", "a counter is above 15");
	for (int i = 0; i < blocked.nb; i++)
		for (HashMap<string, char, HStr>::Node* x = blocked.b[i]; x; x = x->next)
			if (!bl.allPositive(x->key)) return fail("blocklist-counter", "blocked word '" + x->key + "' has a zero counter");
	return true;
}