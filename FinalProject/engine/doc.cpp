#include "engine.h"
using namespace std;

Doc* Engine::newDocRaw(FileNode* node) {
	Doc* d = allocate<Doc>();
	d->id = ++nextFile;
	d->node = node;
	d->lastMod = clock;
	node->doc = d;
	docs.push(d);
	docById.put(d->id, d);
	docgraph.addVertex(d->id);
	return d;
}

Doc* Engine::newDoc(FileNode* node) {
	Doc* d = newDocRaw(node);
	CommitNode* rootCommit = dag.create(nullptr, nullptr, clock);
	rootCommit->refs = 1;
	d->head = rootCommit;
	return d;
}

void Engine::killDoc(Doc* d) {
	index.purgeFile(d->id);
	docgraph.removeVertex(d->id);
	if (d->head) dag.release(d->head);
	docById.erase(d->id);
	for (int i = 0; i < docs.size(); i++)
		if (docs[i] == d) {
			docs.removeAt(i); break;
		}
	deallocate(d);
}

void Engine::as(DynamicArray<string>& args, const string& tail) {
	const string usage = "as <author> add|insert|edit|delete|embed ...";
	if (args.size() < 3) { LF.usage(usage); return; }
	const string& author = args[1];
	const string& action = args[2];

	int    exp = -1;
	bool  need = false;
	string msg_usage;

	if (action == "add") {
		exp = 3; need = true;
		msg_usage = "as <author> add \"text\"";
	}
	else if (action == "insert") {
		exp = 4; need = true;
		msg_usage = "as <author> insert <n> \"text\"";
	}
	else if (action == "edit") {
		exp = 4; need = true;
		msg_usage = "as <author> edit <n> \"text\"";
	}
	else if (action == "delete") {
		exp = 4; need = false;
		msg_usage = "as <author> delete <n>";
	}
	else if (action == "embed") {
		exp = 4; need = false;
		msg_usage = "as <author> embed <name>";
	}
	else {
		LF.usage(usage);
		return;
	}

	if (!need) {
		if (args.size() != exp || !tail.empty()) { LF.usage(msg_usage); return; }
	}
	else if (args.size() < exp || (args.size() == exp && tail.empty())) {
		LF.usage(msg_usage);
		return;
	}

	if (!validAuthor(author)) { LF.printerr("invalid author \"" + author + "\""); return; }
	if (!activedoc) { LF.printerr("no document is open"); return; }

	Doc* doc = activedoc;
	if (action == "embed") { embed(doc, author, args[3]); return; }

	int lineNum = 0;
	if (action != "add" && !integerr(args[3], lineNum)) { LF.usage(msg_usage); return; }

	string text;
	if (need) {
		if (args.size() > exp) { LF.printerr("text must be inside double quotes"); return; }
		if (!confirmquote(tail, text)) return;
	}

	int count = doc->tree.size();

	if (action == "add" || action == "insert") {
		int pos = (action == "add") ? count + 1 : lineNum;
		if (action == "insert" && (lineNum < 1 || lineNum > count + 1)) {
			LF.printerr("cannot insert at line " + LF.stringifynum(lineNum) +
				" (the document has " + LF.stringifynum(count) +
				" lines; use 1 to " + LF.stringifynum(count + 1) + ")");
			return;
		}
		if (count >= 5000) { LF.printerr("limit of 5000 lines per document reached"); return; }
		doInsert(doc, pos, text, author);
		return;
	}
	if (lineNum < 1 || lineNum > count) {
		LF.printerr("line " + LF.stringifynum(lineNum) + " does not exist (the document has " +
			LF.stringifynum(count) + " lines)");
		return;
	}
	AvlNode* targetNode = doc->tree.select(lineNum);

	if (action == "edit") {
		Operation op;
		op.type = OP_EDIT;
		op.id = targetNode->id;
		op.oldText = targetNode->text;
		op.newText = text;
		op.originalauthor = targetNode->author;
		op.currentauthor = author;

		targetNode->text = text;
		targetNode->author = author;
		doc->staged.push(op);
		LF.print_wline("staged EditLine(" + LF.lid(op.id) + ")");
		warnText(lineNum, text);
	}
	else {
		Operation op;
		op.type = OP_DEL;
		op.id = targetNode->id;
		op.anchor = lineNum > 1 ? doc->tree.select(lineNum - 1)->id : 0;
		op.oldText = targetNode->text;
		op.originalauthor = targetNode->author;
		op.currentauthor = author;

		doc->tree.erase(targetNode);
		doc->staged.push(op);
		LF.print_wline("staged DeleteLine(" + LF.lid(op.id) + ")");
	}
}


void Engine::doInsert(Doc* d, int pos, const string& text, const string& author) {
	AvlNode* anchor = nullptr;
	if (pos > 1) anchor = d->tree.select(pos - 1);
	unsigned long long lineId = ++nextLine;

	Operation op;
	op.type = OP_INS;
	op.id = lineId;
	op.anchor = 0;
	if (anchor) op.anchor = anchor->id;
	op.newText = text;
	op.currentauthor = author;

	AvlNode* inserted = d->tree.insertAfter(anchor, lineId, text, author);
	d->staged.push(op);
	LF.print_wline("staged InsertLine(" + LF.lid(lineId) + ")");
	warnText(d->tree.rank(inserted), text);
}

void Engine::embed(Doc* d, const string& author, const string& name) {
	if (!validDir(name))
	{
		LF.printerr("invalid name \"" + name + "\"");
		return;
	}
	string text = "{{embed:" + name + "}}";
	if (text.size() > 200)	{
		LF.printerr("line text is longer than 200 characters");
		return;
	}
	if (d->tree.size() >= 5000)	{
		LF.printerr("limit of 5000 lines per document reached"); return;
	}

	Doc* target = getdoc(absRef(d, name));
	string cycle;
	if (target && wouldCycle(d, target, cycle)) {
		LF.printerr("embed rejected, it would create a cycle");
		LF.print_wline("  " + cycle);
		return;
	}
	doInsert(d, d->tree.size() + 1, text, author);
}

int Engine::blockedCount(Doc* d) {
	int flaggedLines = 0;
	DynamicArray<string> tokens;
	for (AvlNode* x = d->tree.first(); x; x = AVLTree::next(x)) {
		cleanstring(x->text, tokens);
		for (int i = 0; i < tokens.size(); i++)
			if (blocked.find(tokens[i])) {
				flaggedLines++; break;
			}
	}
	return flaggedLines;
}

void Engine::showDoc(Doc* d, int indent, bool isTopLevel) {
	int lineNum = 1;
	for (AvlNode* x = d->tree.first(); x; x = AVLTree::next(x), lineNum++) {
		string pad(indent * 4, ' ');
		if (isTopLevel) LF.print_wline(pad + LF.stringifynum(lineNum) + " [" + x->author + "] " + x->text);
		else LF.print_wline(pad + "[" + x->author + "] " + x->text);

		DynamicArray<string> embeds;
		scandirectory(x->text, 1, embeds);
		for (int i = 0; i < embeds.size(); i++) {
			Doc* childDoc = getdoc(absRef(d, embeds[i]));
			if (!childDoc || indent >= 8) continue;
			if (childDoc->expanding) {
				LF.print_wline(string((indent + 1) * 4, ' ') + "[embed cycle skipped]");
				continue;
			}
			childDoc->expanding = true;
			showDoc(childDoc, indent + 1, false);
			childDoc->expanding = false;
		}
	}
}

void Engine::Show() {
	if (activedoc == nullptr) { LF.printerr("no document is open"); return; }
	Doc* d = activedoc;
	d->expanding = true;
	showDoc(d, 0, true);
	d->expanding = false;

	GraphNode* gn = docgraph.get(d->id);
	int outLinks = 0;
	if (gn != nullptr) outLinks = gn->out[0].size();
	int backLinks = 0;
	if (gn != nullptr) backLinks = gn->in[0].size();
	LF.print_wline(d->node->name + " | head " + LF.cid(d->head->num) + " | " + LF.stringifynum(d->tree.size()) + " lines | staged " + LF.stringifynum(d->staged.size()) + " | links out " + LF.stringifynum(outLinks) + " | backlinks " + LF.stringifynum(backLinks) + " | blocked " + LF.stringifynum(blockedCount(d)));
}

void Engine::Authors() {
	if (activedoc == nullptr) { LF.printerr("no document is open"); return; }
	DynamicArray<string> authors;
	DynamicArray<int> counts;
	for (AvlNode* x = activedoc->tree.first(); x; x = AVLTree::next(x)) {
		int idx = -1;
		for (int i = 0; i < authors.size(); i++) if (authors[i] == x->author) idx = i;
		if (idx < 0) { authors.push(x->author); counts.push(1); }
		else counts[idx]++;
	}
	for (int i = 0; i < authors.size(); i++) {
		LF.print_wline(authors[i] + " " + LF.plural(counts[i], "line"));
	}
}

void Engine::Tac(const string& path) {
	Doc* doc = getdocfromrelative(path);
	if (doc == nullptr) return;
	Stack<AvlNode*> revLines;
	for (AvlNode* x = doc->tree.first(); x; x = AVLTree::next(x)) revLines.push(x);
	while (!revLines.empty()) {
		AvlNode* x = revLines.pop();
		LF.print_wline(LF.stringifynum(doc->tree.rank(x)) + " [" + x->author + "] " + x->text);
	}
}

void Engine::bloomOps(Bloom* filter, CircularQueue<Operation>& ops) {
	DynamicArray<string> tokens;
	for (int i = 0; i < ops.size(); i++) {
		Operation& op = ops.get(i);
		if (op.type == OP_DEL) continue;
		cleanstring(op.newText, tokens);
		for (int j = 0; j < tokens.size(); j++)
			filter->add(tokens[j]);
	}
}

void Engine::Save() {
	if (activedoc == nullptr) { LF.printerr("no document is open"); return; }
	Doc* doc = activedoc;
	if (doc->staged.size() == 0) { LF.print_wline("nothing to save"); return; }

	string cycle;
	if (!applyGraphOps(doc, doc->staged, cycle)) {
		LF.printerr("save rejected, it would create an embed cycle");
		LF.print_wline("  " + cycle);
		return;
	}

	indexOps(doc, doc->staged);
	CommitNode* commit = dag.create(doc->head, nullptr, clock);
	int opCount = doc->staged.size();
	commit->ops.takeFrom(doc->staged);
	bloomOps(commit->bloom, commit->ops);
	setHead(doc, commit);
	doc->lastMod = clock;
	LF.print_wline("saved " + LF.cid(commit->num) + " (" + LF.plural(opCount, "op") + ")");
}

void Engine::Discard() {
	if (activedoc == nullptr) { LF.printerr("no document is open"); return; }
	Doc* doc = activedoc;
	int count = doc->staged.size();
	if (count == 0) { LF.print_wline("nothing to discard"); return; }

	for (int i = count - 1; i >= 0; i--)
		dag.applyOpInverse(doc->tree, doc->staged.get(i));

	doc->staged.clear();
	LF.print_wline("discarded " + LF.plural(count, "staged op"));
}