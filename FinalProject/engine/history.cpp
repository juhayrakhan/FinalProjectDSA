#include "engine.h"
#include "../basic structures/mergesort.h"
using namespace std;

void Engine::setHead(Doc* d, CommitNode* c) {
	dag.retain(c);
	CommitNode* oldHead = d->head;
	d->head = c;
	if (oldHead) dag.release(oldHead);
}

void Engine::Log() {
	if (!activedoc) { LF.printerr("no document is open"); return; }
	for (CommitNode* c = activedoc->head; c; c = c->p1) {
		string entry = LF.cid(c->num) + " t=" + LF.stringifynum(c->clock) + " depth " + LF.stringifynum(c->depth);
		if (!c->p1)
			entry += " root";
		else {
			entry += " ops " + LF.stringifynum(c->ops.size());
			if (c->p2) entry += " merges " + LF.cid(c->p2->num);
			DynamicArray<string> authors;
			for (int i = 0; i < c->ops.size(); i++)
				if (!exists(authors, c->ops.get(i).currentauthor))
					authors.push(c->ops.get(i).currentauthor);
			entry += " authors ";
			for (int i = 0; i < authors.size(); i++)
				entry += (i ? ", " : "") + authors[i];
		}
		LF.print_wline(entry);
	}
}

void Engine::View(const string& commitStr) {
	if (!activedoc) { LF.printerr("no document is open"); return; }
	int num = 0;
	if (!isACommit(commitStr, num)) { LF.usage("view <commit>"); return; }

	CommitNode* targetCommit = nullptr;
	for (CommitNode* c = activedoc->head; c; c = c->p1)
		if (c->num == (unsigned int)num) {
			targetCommit = c; break; }
	if (!targetCommit) {
		LF.printerr(commitStr + " is not in the first-parent history of " + activedoc->node->name);
		return;
	}
	AVLTree snapshot;
	dag.replay(targetCommit, snapshot);
	LF.print_wline("view " + commitStr + " (read-only, " + LF.plural(snapshot.size(), "line") + ")");
	int lineNum = 1;
	for (AvlNode* x = snapshot.first(); x; x = AVLTree::next(x), lineNum++) 
		LF.print_wline(LF.stringifynum(lineNum) + " [" + x->author + "] " + x->text);
}

void Engine::Fork(const string& srcPath, const string& newName) {
	Doc* srcDoc = getdocfromrelative(srcPath);
	if (!srcDoc) return;
	if (srcDoc->staged.size()) {
		LF.printerr(srcDoc->node->name + " has staged changes; save or discard first");
		return;
	}

	FileNode* parentFolder = srcDoc->node->parent;
	if (!validfilename(newName, parentFolder)) return;
	if (doclimitreached()) return;

	FileNode* newNode = files.createNode(parentFolder, newName, true);
	Doc* forkDoc = newDocRaw(newNode);
	forkDoc->tree.copyFrom(srcDoc->tree);
	forkDoc->head = srcDoc->head;
	dag.retain(srcDoc->head);
	docgraph.copyForFork(srcDoc->id, forkDoc->id);
	index.copyFile(srcDoc->id, forkDoc->id);

	LF.print_wline("created " + newName + " (F" + LF.stringifynum(forkDoc->id) + ") as a fork of " + srcPath + " at " + LF.cid(forkDoc->head->num));
	healAll();
}

void Engine::Common(const string& docA, const string& docB) {
	Doc* x = getdocfromrelative(docA); if (!x) return;
	Doc* y = getdocfromrelative(docB); if (!y) return;

	DynamicArray<CommitNode*> listA, listB;
	CommitNode* lca = nullptr;
	int stampA = 0, stampB = 0;
	dag.findLCA(x->head, y->head, lca, listA, listB, stampA, stampB);

	if (!lca) { LF.printerr(docA + " and " + docB + " share no common ancestor"); return; }
	LF.print_wline("common ancestor: " + LF.cid(lca->num) + " (depth " + LF.stringifynum(lca->depth) + ")");

	for (int side = 0; side < 2; side++) {
		DynamicArray<CommitNode*>& sideList = side ? listB : listA;
		DynamicArray<int> aheadIds;
		for (int i = 0; i < sideList.size(); i++) {
			if (side ? sideList[i]->markA != stampA : sideList[i]->markB != stampB) {
				aheadIds.push(sideList[i]->num);
			}
		}
		stableSort(aheadIds, [](int a, int b) { return a > b; });
		string msg = (side ? docB : docA) + " is " + LF.plural(aheadIds.size(), "commit") + " ahead";
		if (aheadIds.size()) {
			msg += " (";
			for (int i = 0; i < aheadIds.size(); i++) msg += (i ? ", " : "") + LF.cid((unsigned int)aheadIds[i]);
			msg += ")";
		}
		LF.print_wline(msg);
	}
}

int Engine::resolveConflict(unsigned long long id, const string& kind, const string& curTxt, const string& incTxt, HashMap<unsigned long long, int, HId>& decisions) {
	int* cached = decisions.find(id);
	if (cached) return *cached;

	LF.print_wline("conflict on " + LF.lid(id) + " (" + kind + ")");
	LF.print_wline("current : " + curTxt);
	LF.print_wline("incoming: " + incTxt);

	string prompt = "choose keep or take (or abort): ";
	for (;;) {
		LF.printt(prompt);
		string ans;
		if (!readAnswer(ans)) { LF.print_wline(""); return 2; }
		int choice = -1;
		if (ans == "keep") choice = 0;
		else if (ans == "take") choice = 1;
		else if (ans == "abort") choice = 2;
		if (choice < 0) { prompt = "choose keep, take or abort: "; continue; }
		if (choice < 2) decisions.put(id, choice);
		return choice;
	}
}

void Engine::Merge(const string& inName, const string& tgName) {
	Doc* incoming = getdocfromrelative(inName); if (!incoming) return;
	Doc* target = getdocfromrelative(tgName); if (!target) return;

	if (incoming == target) { LF.printerr("a document cannot be merged into itself"); return; }
	if (target->staged.size()) { LF.printerr(target->node->name + " has staged changes; save or discard first"); return; }
	if (incoming->staged.size()) { LF.printerr(incoming->node->name + " has staged changes; save or discard first"); return; }

	DynamicArray<CommitNode*> listA, listB;
	CommitNode* lca = nullptr;
	int stampA = 0, stampB = 0;
	dag.findLCA(target->head, incoming->head, lca, listA, listB, stampA, stampB);

	if (incoming->head->markA == stampA) { LF.print_wline("already up to date"); return; }
	if (!lca) { LF.printerr(inName + " and " + tgName + " share no common ancestor"); return; }

	Stack<CommitNode*> incomingCommits;
	for (CommitNode* c = incoming->head; c && c->markA != stampA; c = c->p1) {
		incomingCommits.push(c);
	}

	HashMap<unsigned long long, Touch, HId> targetEdits;
	for (CommitNode* c = target->head; c && c->markB != stampB; c = c->p1) {
		for (int i = c->ops.size() - 1; i >= 0; i--) {
			Operation& op = c->ops.get(i);
			if (op.type == OP_INS || targetEdits.find(op.id)) continue;
			Touch tc;
			tc.kind = (op.type == OP_EDIT) ? 1 : 2;
			tc.prev = op.anchor;
			targetEdits.put(op.id, tc);
		}
	}

	AVLTree workTree;
	workTree.copyFrom(target->tree);
	CircularQueue<Operation> appliedOps;
	HashMap<unsigned long long, int, HId> decisions;
	int nApp = 0, nSkip = 0, nKept = 0, nNote = 0;
	bool aborted = false;

	while (!incomingCommits.empty() && !aborted) {
		CommitNode* c = incomingCommits.pop();
		for (int i = 0; i < c->ops.size() && !aborted; i++) {
			Operation& op = c->ops.get(i);
			if (op.type == OP_INS) {
				if (workTree.find(op.id)) { nSkip++; continue; }
				unsigned long long anchorUsed = op.anchor;
				AvlNode* anchorNode = nullptr;
				if (op.anchor) {
					anchorNode = workTree.find(op.anchor);
					if (!anchorNode) {
						anchorNode = workTree.last();
						anchorUsed = anchorNode ? anchorNode->id : 0;
						nNote++;
						LF.print_wline("note: " + LF.lid(op.id) + " appended at the end because its anchor " + LF.lid(op.anchor) + " no longer exists");
					}
				}
				AvlNode* inserted = workTree.insertAfter(anchorNode, op.id, op.newText, op.currentauthor);
				Operation rec;
				rec.type = OP_INS; rec.id = op.id; rec.anchor = anchorUsed;
				rec.newText = op.newText; rec.currentauthor = op.currentauthor;
				appliedOps.push(rec);
				nApp++;
				warnText(workTree.rank(inserted), op.newText);
			}
			else if (op.type == OP_DEL) {
				AvlNode* node = workTree.find(op.id);
				if (!node) { nSkip++; continue; }
				if (targetEdits.find(op.id)) {
					int choice = resolveConflict(op.id, "delete vs edit", "\"" + node->text + "\"", "(deleted)", decisions);
					if (choice == 2) { aborted = true; break; }
					if (choice == 0) { nKept++; continue; }
				}
				int rk = workTree.rank(node);
				Operation rec;
				rec.type = OP_DEL; rec.id = op.id;
				rec.anchor = rk > 1 ? workTree.select(rk - 1)->id : 0;
				rec.oldText = node->text; rec.originalauthor = node->author; rec.currentauthor = op.currentauthor;
				workTree.erase(node);
				appliedOps.push(rec);
				nApp++;
			}
			else {
				AvlNode* node = workTree.find(op.id);
				if (node && node->text == op.newText) { nSkip++; continue; }
				Touch* tc = targetEdits.find(op.id);
				if (!node) {
					if (!tc || tc->kind != 2) { nSkip++; continue; }
					int choice = resolveConflict(op.id, "edit vs delete", "(deleted)", "\"" + op.newText + "\"", decisions);
					if (choice == 2) { aborted = true; break; }
					if (choice == 0) { nKept++; continue; }

					AvlNode* anchorNode = nullptr;
					if (tc->prev) {
						anchorNode = workTree.find(tc->prev);
						if (!anchorNode) anchorNode = workTree.last();
					}
					AvlNode* inserted = workTree.insertAfter(anchorNode, op.id, op.newText, op.currentauthor);
					Operation rec;
					rec.type = OP_INS; rec.id = op.id; rec.anchor = anchorNode ? anchorNode->id : 0;
					rec.newText = op.newText; rec.currentauthor = op.currentauthor;
					appliedOps.push(rec);
					nApp++;
					warnText(workTree.rank(inserted), op.newText);
					continue;
				}
				if (tc) {
					int choice = resolveConflict(op.id, "edit vs edit", "\"" + node->text + "\"", "\"" + op.newText + "\"", decisions);
					if (choice == 2) { aborted = true; break; }
					if (choice == 0) { nKept++; continue; }
				}
				Operation rec;
				rec.type = OP_EDIT; rec.id = op.id; rec.oldText = node->text; rec.newText = op.newText;
				rec.originalauthor = node->author; rec.currentauthor = op.currentauthor;
				node->text = op.newText;
				node->author = op.currentauthor;
				appliedOps.push(rec);
				nApp++;
				warnText(workTree.rank(node), op.newText);
			}
		}
	}

	if (aborted) { LF.print_wline("merge aborted, nothing changed"); return; }
	if (workTree.size() > 5000) { LF.printerr("merge would exceed 5000 lines; nothing changed"); return; }

	string cyclePath;
	if (!applyGraphOps(target, appliedOps, cyclePath)) {
		LF.printerr("merge rejected, it would create an embed cycle");
		LF.print_wline("  " + cyclePath);
		return;
	}

	indexOps(target, appliedOps);
	CommitNode* mergeCommit = dag.create(target->head, incoming->head, clock);
	mergeCommit->ops.takeFrom(appliedOps);
	bloomOps(mergeCommit->bloom, mergeCommit->ops);
	setHead(target, mergeCommit);
	target->tree.swapWith(workTree);
	target->lastMod = clock;
	LF.print_wline("merged " + inName + " into " + tgName + " as " + LF.cid(mergeCommit->num) + ": " +
	LF.stringifynum(nApp) + " applied, " + LF.stringifynum(nSkip) + " skipped, " +
	LF.stringifynum(nKept) + " kept, " + LF.stringifynum(nNote) + " noted");
}
