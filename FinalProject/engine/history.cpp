#include "engine.h"
using namespace std;

CommitNode* Engine::newCommit(CommitNode* p1, CommitNode* p2) {
	CommitNode* c = allocate<CommitNode>();
	c->num = ++nextCommit; c->p1 = p1; c->p2 = p2; c->tick = tick;
	c->depth = p1 ? 1 + getMax(p1->depth, p2 ? p2->depth : 0) : 0;
	c->bloom = new Bloom(bloomM, bloomK);
	track::made++;
	if (p1) c->bloom->copyFrom(*p1->bloom);       		if (p2) c->bloom->orWith(*p2->bloom);         		if (p1) p1->refs++;
	if (p2) p2->refs++;
	commits.put(c->num, c);
	return c;
}

void Engine::release(CommitNode* c) {
	Stack<CommitNode*> s;
	s.push(c);
	while (!s.empty()) {
		CommitNode* x = s.pop();
		if (--x->refs > 0) continue;
		if (x->p1) s.push(x->p1);
		if (x->p2) s.push(x->p2);
		commits.erase(x->num);
		deallocate(x);
	}
}

void Engine::setHead(Doc* d, CommitNode* c) {
	c->refs++;
	CommitNode* old = d->head;
	d->head = c;
	if (old) release(old);
}

int Engine::stamp(CommitNode* h, int which, DynamicArray<CommitNode*>* list) {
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

void Engine::lcaOf(Doc* a, Doc* b, CommitNode*& lca, DynamicArray<CommitNode*>& la, DynamicArray<CommitNode*>& lb, int& sa, int& sb) {
	sa = stamp(a->head, 0, &la);
	sb = stamp(b->head, 1, &lb);
	lca = 0;
	for (int i = 0; i < la.size(); i++) {
		CommitNode* c = la[i];
		if (c->markB != sb) continue;
		if (!lca || c->depth > lca->depth || (c->depth == lca->depth && c->num < lca->num)) lca = c;
	}
}

void Engine::replay(CommitNode* head, LineTree& t) {
	Stack<CommitNode*> s;
	for (CommitNode* c = head; c; c = c->p1) s.push(c);
	while (!s.empty()) {
		CommitNode* c = s.pop();
		for (int i = 0; i < c->ops.size(); i++) applyFwd(t, c->ops.get(i));
	}
}

void Engine::cmdLog() {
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

void Engine::cmdView(const string& a) {
	if (!cur) { LF.printerr("no document is open"); return; }
	int k = 0;
	bool ok = a.size() > 1 && a[0] == 'c' && integerr(a.substr(1), k);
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

void Engine::cmdFork(const string& src, const string& nn) {
	Doc* s = resolveDoc(src);
	if (!s) return;
	if (s->staged.size()) { LF.printerr(s->node->name + " has staged changes; save or discard first"); return; }
	FileNode* par = s->node->parent;
	if (!nameOk(nn, par)) return;
	if (docLimit()) return;
	FileNode* node = mkNode(par, nn, true);
	Doc* d = newDocRaw(node);                  		d->tree.copyFrom(s->tree);                 		d->head = s->head; s->head->refs++;        		for (int k = 0; k < 2; k++) {
		for (int i = 0; i < s->out[k].size(); i++) {
			Doc** t = docById.find(s->out[k][i].other);
			if (t) edgeAdd(d, *t, k, s->out[k][i].count);
		}
		for (int i = 0; i < s->unres[k].size(); i++) d->unres[k].push(s->unres[k][i]);
	}
	index.copyFile(s->id, d->id);              		LF.print_wline("created " + nn + " (F" + LF.stringifynum(d->id) + ") as a fork of " + src + " at " + LF.cid(d->head->num));
	healAll();
}

void Engine::cmdCommon(const string& a, const string& b) {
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

int Engine::resolveConflict(unsigned long long id, const string& kind, const string& curTxt, const string& incTxt, HashMap<unsigned long long, int, HId>& dec) {
	int* r = dec.find(id);
	if (r) return *r;
	LF.print_wline("conflict on " + LF.lid(id) + " (" + kind + ")");
	LF.print_wline("current : " + curTxt);
	LF.print_wline("incoming: " + incTxt);
	string prompt = "choose keep or take (or abort): ";
	for (;;) {
		LF.printt(prompt);
		string a;
		if (!readAnswer(a)) { LF.print_wline(""); return 2; }       			int v = -1;
		if (a == "keep") v = 0; else if (a == "take") v = 1; else if (a == "abort") v = 2;
		if (v < 0) { prompt = "choose keep, take or abort: "; continue; }
		if (v < 2) dec.put(id, v);
		return v;
	}
}

void Engine::cmdMerge(const string& inName, const string& tgName) {
	Doc* in2 = resolveDoc(inName); if (!in2) return;
	Doc* tg = resolveDoc(tgName); if (!tg) return;
	if (in2 == tg) { LF.printerr("a document cannot be merged into itself"); return; }
	if (tg->staged.size()) { LF.printerr(tg->node->name + " has staged changes; save or discard first"); return; }
	if (in2->staged.size()) { LF.printerr(in2->node->name + " has staged changes; save or discard first"); return; }
	DynamicArray<CommitNode*> la, lb; CommitNode* lca; int sa, sb;
	lcaOf(tg, in2, lca, la, lb, sa, sb);          		if (in2->head->markA == sa) { LF.print_wline("already up to date"); return; }
	if (!lca) { LF.printerr(inName + " and " + tgName + " share no common ancestor"); return; }

	Stack<CommitNode*> stk;
	for (CommitNode* c = in2->head; c && c->markA != sa; c = c->p1) stk.push(c);
	HashMap<unsigned long long, Touch, HId> touched;
	for (CommitNode* c = tg->head; c && c->markB != sb; c = c->p1) {
		for (int i = c->ops.size() - 1; i >= 0; i--) {
			Operation& o = c->ops.get(i);
			if (o.type == OP_INS || touched.find(o.id)) continue;
			Touch tc; tc.kind = o.type == OP_EDIT ? 1 : 2; tc.prev = o.anchor;
			touched.put(o.id, tc);
		}
	}
	LineTree work;                                 		work.copyFrom(tg->tree);
	CircularQueue<Operation> applied;
	HashMap<unsigned long long, int, HId> dec;
	int nApp = 0, nSkip = 0, nKept = 0, nNote = 0;
	bool aborted = false;
	while (!stk.empty() && !aborted) {
		CommitNode* c = stk.pop();
		for (int i = 0; i < c->ops.size() && !aborted; i++) {
			Operation& o = c->ops.get(i);                 				if (o.type == OP_INS) {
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
					AvlNode* a = 0;                  						if (tc->prev) { a = work.find(tc->prev); if (!a) a = work.last(); }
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
	string cyc;
	if (!applyGraphOps(tg, applied, cyc)) {
		LF.printerr("merge rejected, it would create an embed cycle");
		LF.print_wline("  " + cyc);
		return;
	}
	indexOps(tg, applied);
	CommitNode* c = newCommit(tg->head, in2->head);    		c->ops.takeFrom(applied);
	bloomOps(c->bloom, c->ops);
	setHead(tg, c);
	tg->tree.swapWith(work);
	tg->lastMod = tick;
	LF.print_wline("merged " + inName + " into " + tgName + " as " + LF.cid(c->num) + ": " + LF.stringifynum(nApp) + " applied, " + LF.stringifynum(nSkip) +
		" skipped, " + LF.stringifynum(nKept) + " kept, " + LF.stringifynum(nNote) + " noted");
}
