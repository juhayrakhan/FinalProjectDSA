#include "engine.h"
using namespace std;

void Engine::cmdCheck(const string& a) {
	if (a == "on") { checkOn = true; checkCount = 0; }
	else if (a == "off") finishCheck();
	else LF.usage("check on|off");
}

bool Engine::fail(const string& name, const string& detail) {
	cout << "INVARIANT FAILED: " << name << ": " << detail << "\n";   		halted = true; checkOn = false;
	return false;
}

bool Engine::cycRec(Doc* d, int gray, int black) {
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

bool Engine::runCheck() {
	DynamicArray<LineTree*> sv; DynamicArray<char> owned;    		for (int i = 0; i < docs.size(); i++) {
		Doc* d = docs[i];
		if (d->staged.size() == 0) { sv.push(&d->tree); owned.push(0); }
		else { LineTree* t = allocate<LineTree>(); replay(d->head, *t); sv.push(t); owned.push(1); }
	}
	bool ok = checkInner(sv);
	for (int i = 0; i < sv.size(); i++) if (owned[i]) deallocate(sv[i]);
	return ok;
}

bool Engine::checkInner(DynamicArray<LineTree*>& sv) {
	string why;
	for (int i = 0; i < docs.size(); i++) {
		if (!docs[i]->tree.verify(why)) {
			int k = why.find('|');
			return fail(why.substr(0, k), docs[i]->node->name + ", " + why.substr(k + 1));
		}
	}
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
	if (!index.verify(why)) return fail("bplus-structure", why);
	for (int i = 0; i < docs.size(); i++) {
		Doc* d = docs[i];
		DynamicArray<string> tk;
		for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
			distinctTok(x->text, tk);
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
				DynamicArray<string> tk; distinctTok(n->text, tk);
				if (!hasTok(tk, l->keys[i])) return fail("index-token", LF.lid(p.line) + " does not contain '" + l->keys[i] + "'");
			}
	for (int i = 0; i < docs.size(); i++) {
		if (docs[i]->inBin) continue;
		DynamicArray<string> tk;
		for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
			tokenize(x->text, tk);
			for (int j = 0; j < tk.size(); j++)
				if (!docs[i]->head->bloom->test(tk[j])) return fail("bloom-false-negative", docs[i]->node->name + " head filter misses '" + tk[j] + "'");
		}
	}
	for (int i = 0; i < docs.size(); i++) {
		Doc* d = docs[i];
		for (int k = 0; k < 2; k++) {
			if (d->inBin) {
				if (d->out[k].size() || d->in[k].size() || d->unres[k].size()) return fail("graph-bin", d->node->name + " is in the bin but has graph entries");
				continue;
			}
			DynamicArray<Delta> ex;
			for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) textDeltas(d, x->text, 1, ex);
			int entries = 0;
			for (int j = 0; j < ex.size(); j++) {
				if (ex[j].k != k) continue;
				entries++;
				Doc* t = docAt(ex[j].path);
				bool good = false;
				if (t) {
					Edge* e = findEdge(d->out[k], t->id);
					if (e && e->count == ex[j].d) good = true;
					else if (k == 1 && unresCount(d, k, ex[j].path) == ex[j].d) good = true;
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
	for (unsigned int i = 0; i < bl.m; i++) if (bl.c[i] > 15) return fail("blocklist-counter", "a counter is above 15");
	for (int i = 0; i < blocked.nb; i++)
		for (HashMap<string, char, HStr>::Node* x = blocked.b[i]; x; x = x->next)
			if (!bl.allPositive(x->key)) return fail("blocklist-counter", "blocked word '" + x->key + "' has a zero counter");
	return true;
}