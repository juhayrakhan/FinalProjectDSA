#include "engine.h"
using namespace std;

Doc* Engine::newDocRaw(FileNode* node) {
	Doc* d = allocate<Doc>();
	d->id = ++nextFile; d->node = node; d->lastMod = tick;
	node->doc = d;
	docs.push(d);
	docById.put(d->id, d);
	return d;
}

Doc* Engine::newDoc(FileNode* node) {
	Doc* d = newDocRaw(node);
	CommitNode* c = newCommit(0, 0);
	c->refs = 1;
	d->head = c;
	return d;
}

void Engine::killDoc(Doc* d) {
	index.purgeFile(d->id);
	if (d->head) release(d->head);
	docById.erase(d->id);
	for (int i = 0; i < docs.size(); i++) if (docs[i] == d) { docs.removeAt(i); break; }
	deallocate(d);
}

void Engine::applyFwd(LineTree& t, const Operation& o) {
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

void Engine::applyInv(LineTree& t, const Operation& o) {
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

void Engine::cmdAs(DynamicArray<string>& t, const string& tail) {
	if (t.size() < 3) { LF.usage("as <author> add|insert|edit|delete|embed ..."); return; }
	const string& sub = t[2];
	const string& author = t[1];
	bool hasText = sub == "add" || sub == "insert" || sub == "edit";
	int need = sub == "add" ? 3 : (sub == "insert" || sub == "edit" || sub == "delete" || sub == "embed") ? 4 : -1;
	if (need < 0) { LF.usage("as <author> add|insert|edit|delete|embed ..."); return; }
	string us = sub == "add" ? "as <author> add \"text\"" : sub == "insert" ? "as <author> insert <n> \"text\"" :
		sub == "edit" ? "as <author> edit <n> \"text\"" : sub == "delete" ? "as <author> delete <n>" :
		"as <author> embed <name>";
	if (!hasText) { if (t.size() != need || !tail.empty()) { LF.usage(us); return; } }
	else if (t.size() < need || (t.size() == need && tail.empty())) { LF.usage(us); return; }
	if (!validAuthor(author)) { LF.printerr("invalid author \"" + author + "\""); return; }
	if (!cur) { LF.printerr("no document is open"); return; }
	Doc* d = cur;
	if (sub == "embed") { cmdEmbed(d, author, t[3]); return; }
	int n = 0;
	if (sub != "add" && !integerr(t[3], n)) { LF.usage(us); return; }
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
		doInsert(d, pos, text, author);
		return;
	}
	if (n < 1 || n > lines) { LF.printerr("line " + LF.stringifynum(n) + " does not exist (the document has " + LF.stringifynum(lines) + " lines)"); return; }
	AvlNode* x = d->tree.select(n);
	if (sub == "edit") {
		Operation o; o.type = OP_EDIT; o.id = x->id; o.oldText = x->text; o.newText = text; o.originalauthor = x->author; o.currentauthor = author;
		x->text = text; x->author = author;
		d->staged.push(o);
		LF.print_wline("staged EditLine(" + LF.lid(o.id) + ")");
		warnText(n, text);
	}
	else {
		Operation o; o.type = OP_DEL; o.id = x->id; o.anchor = n > 1 ? d->tree.select(n - 1)->id : 0;
		o.oldText = x->text; o.originalauthor = x->author; o.currentauthor = author;
		d->tree.erase(x);
		d->staged.push(o);
		LF.print_wline("staged DeleteLine(" + LF.lid(o.id) + ")");
	}
}

void Engine::doInsert(Doc* d, int pos, const string& text, const string& currentauthor) {
	AvlNode* anchor = pos > 1 ? d->tree.select(pos - 1) : 0;
	unsigned long long id = ++nextLine;
	Operation o; o.type = OP_INS; o.id = id; o.anchor = anchor ? anchor->id : 0; o.newText = text; o.currentauthor = currentauthor;
	AvlNode* nn = d->tree.insertAfter(anchor, id, text, currentauthor);
	d->staged.push(o);
	LF.print_wline("staged InsertLine(" + LF.lid(id) + ")");
	warnText(d->tree.rank(nn), text);
}

void Engine::cmdEmbed(Doc* d, const string& currentauthor, const string& name) {
	if (!validRef(name)) { LF.printerr("invalid name \"" + name + "\""); return; }
	string text = "{{embed:" + name + "}}";
	if (text.size() > 200) { LF.printerr("line text is longer than 200 characters"); return; }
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

int Engine::blockedCount(Doc* d) {
	int c = 0;
	DynamicArray<string> tk;
	for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) {
		tokenize(x->text, tk);
		for (int i = 0; i < tk.size(); i++) if (blocked.find(tk[i])) { c++; break; }
	}
	return c;
}

void Engine::showDoc(Doc* d, int indent, bool top) {
	int n = 1;
	for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x), n++) {
		string pre(indent * 4, ' ');
		if (top) LF.print_wline(pre + LF.stringifynum(n) + " [" + x->author + "] " + x->text);
		else LF.print_wline(pre + "[" + x->author + "] " + x->text);
		DynamicArray<string> refs;
		scanRefs(x->text, 1, refs);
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

void Engine::cmdShow() {
	if (!cur) { LF.printerr("no document is open"); return; }
	Doc* d = cur;
	d->expanding = true;
	showDoc(d, 0, true);
	d->expanding = false;
	LF.print_wline(d->node->name + " | head " + LF.cid(d->head->num) + " | " + LF.stringifynum(d->tree.size()) + " lines | staged " + LF.stringifynum(d->staged.size()) +
		" | links out " + LF.stringifynum(d->out[0].size()) + " | backlinks " + LF.stringifynum(d->in[0].size()) + " | blocked " + LF.stringifynum(blockedCount(d)));
}

void Engine::cmdAuthors() {
	if (!cur) { LF.printerr("no document is open"); return; }
	DynamicArray<string> names; DynamicArray<int> cnt;
	for (AvlNode* x = cur->tree.first(); x; x = LineTree::next(x)) {
		int k = -1;
		for (int i = 0; i < names.size(); i++) if (names[i] == x->author) k = i;
		if (k < 0) { names.push(x->author); cnt.push(1); }
		else cnt[k]++;
	}
	for (int i = 0; i < names.size(); i++) LF.print_wline(names[i] + " " + LF.plural(cnt[i], "line"));
}

void Engine::cmdTac(const string& a) {
	Doc* d = resolveDoc(a);
	if (!d) return;
	Stack<AvlNode*> st;                          		for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) st.push(x);
	while (!st.empty()) {
		AvlNode* x = st.pop();
		LF.print_wline(LF.stringifynum(d->tree.rank(x)) + " [" + x->author + "] " + x->text);
	}
}

void Engine::bloomOps(Bloom* b, CircularQueue<Operation>& ops) {
	DynamicArray<string> tk;
	for (int i = 0; i < ops.size(); i++) {
		Operation& o = ops.get(i);
		if (o.type == OP_DEL) continue;
		tokenize(o.newText, tk);
		for (int j = 0; j < tk.size(); j++) b->add(tk[j]);
	}
}

void Engine::cmdSave() {
	if (!cur) { LF.printerr("no document is open"); return; }
	Doc* d = cur;
	if (d->staged.size() == 0) { LF.print_wline("nothing to save"); return; }
	string cyc;
	if (!applyGraphOps(d, d->staged, cyc)) {
		LF.printerr("save rejected, it would create an embed cycle");
		LF.print_wline("  " + cyc);
		return;
	}
	indexOps(d, d->staged);
	CommitNode* c = newCommit(d->head, 0);
	int nops = d->staged.size();
	c->ops.takeFrom(d->staged);
	bloomOps(c->bloom, c->ops);
	setHead(d, c);
	d->lastMod = tick;
	LF.print_wline("saved " + LF.cid(c->num) + " (" + LF.plural(nops, "op") + ")");
}

void Engine::cmdDiscard() {
	if (!cur) { LF.printerr("no document is open"); return; }
	Doc* d = cur;
	int n = d->staged.size();
	if (n == 0) { LF.print_wline("nothing to discard"); return; }
	for (int i = n - 1; i >= 0; i--) applyInv(d->tree, d->staged.get(i));   		d->staged.clear();
	LF.print_wline("discarded " + LF.plural(n, "staged op"));
}
