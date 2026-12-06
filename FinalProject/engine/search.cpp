#include "engine.h"
#include "../basic structures/mergesort.h"
#include "../basic structures/minheap.h"
using namespace std;

/// complete 

static bool sortFileLineingsAsc(const FileLine& a, const FileLine& b) {
	return cmpFileLine(a, b) < 0;
}

static bool sortWordsAsc(const string& a, const string& b) {
	return a < b;
}

string Engine::absRef(Doc* doc, const string& refPath) {
	if (refPath[0] == '/') return refPath;
	string folder = doc->node->parent->path;
	if (folder == "/") return "/" + refPath;
	return folder + "/" + refPath;
}

bool Engine::wouldCycle(Doc* source, Doc* destination, string& cycle) {
	DynamicArray<unsigned int> cycleIds;
	if (!docgraph.wouldCreateCycle(source->id, destination->id, cycleIds)) return false;

	if (source == destination) {
		cycle = display(source) + " -> " + display(destination);
		return true;
	}

	cycle = "";
	for (int i = cycleIds.size() - 1; i >= 0; i--) {
		Doc** nodeDoc = docById.find(cycleIds[i]);
		if (nodeDoc) cycle += display(*nodeDoc) + " -> ";
	}
	cycle += display(destination);
	return true;
}

bool Engine::addRef(Doc* source, int kind, const string& path, int delta, string* cycleOut, int mode, int* appliedType) {
	Doc* destination = getdoc(path);
	int status = 0;

	if (delta > 0) {
		if (destination) {
			if (kind == 1 && mode != 0 && !docgraph.hasEdge(source->id, destination->id, kind)) {
				string cycleStr;
				if (wouldCycle(source, destination, cycleStr)) {
					if (mode == 1) {
						if (cycleOut) *cycleOut = cycleStr;
						return false;
					}
					docgraph.addUnresolved(source->id, kind, path, delta);
					if (appliedType) *appliedType = 2;
					return true;
				}
			}
			docgraph.addEdge(source->id, destination->id, kind, delta);
			status = 1;
		}
		else {
			docgraph.addUnresolved(source->id, kind, path, delta);
			status = 2;
		}
	}
	else {
		if (destination && docgraph.hasEdge(source->id, destination->id, kind)) {
			docgraph.addEdge(source->id, destination->id, kind, delta);
			status = 1;
		}
		else {
			docgraph.addUnresolved(source->id, kind, path, delta);
			status = 2;
		}
	}

	if (appliedType) *appliedType = status;
	return true;
}

void Engine::addDelta(DynamicArray<Delta>& deltas, int kind, const string& path, int change) {
	for (int i = 0; i < deltas.size(); i++)
		if (deltas[i].k == kind && deltas[i].path == path) {
			deltas[i].d += change;
			return;
	}
	Delta entry;
	entry.k = kind;
	entry.path = path;
	entry.d = change;
	deltas.push(entry);
}

void Engine::textDeltas(Doc* doc, const string& text, int sign, DynamicArray<Delta>& deltas) {
	for (int kind = 0; kind < 2; kind++) {
		DynamicArray<string> refs;
		scandirectory(text, kind, refs);
		for (int i = 0; i < refs.size(); i++)
			addDelta(deltas, kind, absRef(doc, refs[i]), sign);
	}
}

bool Engine::applyGraphOps(Doc* doc, CircularQueue<Operation>& ops, string& cycle) {
	DynamicArray<Delta> deltas;
	for (int i = 0; i < ops.size(); i++) {
		Operation& op = ops.get(i);
		if (op.type == 1) {
			textDeltas(doc, op.newText, 1, deltas);
		}
		else if (op.type == 2) {
			textDeltas(doc, op.oldText, -1, deltas);
		}
		else {
			textDeltas(doc, op.oldText, -1, deltas);
			textDeltas(doc, op.newText, 1, deltas);
		}
	}

	DynamicArray<int> appliedTypes;
	for (int i = 0; i < deltas.size(); i++) {
		int status = 0;
		if (deltas[i].d != 0 && !addRef(doc, deltas[i].k, deltas[i].path, deltas[i].d, &cycle, 1, &status)) {
			// Roll back previously applied deltas so failed saves/merges stay atomic
			for (int j = i - 1; j >= 0; j--) {
				if (deltas[j].d == 0) continue;
				if (appliedTypes[j] == 1) {
					Doc* targetDoc = getdoc(deltas[j].path);
					if (targetDoc) docgraph.addEdge(doc->id, targetDoc->id, deltas[j].k, -deltas[j].d);
				}
				else {
					docgraph.addUnresolved(doc->id, deltas[j].k, deltas[j].path, -deltas[j].d);
				}
			}
			return false;
		}
		appliedTypes.push(status);
	}
	return true;
}

void Engine::rebuildGraph(Doc* doc) {
	for (AvlNode* node = doc->tree.first(); node; node = AVLTree::next(node))
		for (int kind = 0; kind < 2; kind++) {
			DynamicArray<string> refs;
			scandirectory(node->text, kind, refs);
			for (int i = 0; i < refs.size(); i++) 
				addRef(doc, kind, absRef(doc, refs[i]), 1, nullptr, kind ? 2 : 0);
	}
}

void Engine::healAll() {
	for (int docIdx = 0; docIdx < docs.size(); docIdx++) {
		Doc* source = docs[docIdx];
		if (source->inBin) continue;
		GraphNode* graphNode = docgraph.get(source->id);
		if (!graphNode) continue;

		for (int kind = 0; kind < 2; kind++) {
			for (int i = 0; i < graphNode->unres[kind].size();) {
				Doc* destination = getdoc(graphNode->unres[kind][i].path);
				string cycleStr;
				if (destination && !(kind == 1 && wouldCycle(source, destination, cycleStr))) {
					docgraph.addEdge(source->id, destination->id, kind, graphNode->unres[kind][i].count);
					graphNode->unres[kind].removeAt(i);
				}
				else {
					i++;
				}
			}
		}
	}
}

void Engine::idxAdd(Doc* doc, unsigned long long lineId, const string& text) {
	DynamicArray<string> words;
	uniquewords(text, words);
	FileLine post;
	post.file = doc->id;
	post.line = lineId;
	for (int i = 0; i < words.size(); i++)
		index.insert(words[i], post);
}

void Engine::idxDel(Doc* doc, unsigned long long lineId, const string& text) {
	DynamicArray<string> words;
	uniquewords(text, words);
	FileLine post;
	post.file = doc->id;
	post.line = lineId;
	for (int i = 0; i < words.size(); i++)
		index.remove(words[i], post);
}

void Engine::indexOps(Doc* doc, CircularQueue<Operation>& ops) {
	for (int i = 0; i < ops.size(); i++) {
		Operation& op = ops.get(i);
		if (op.type == 1) 
			idxAdd(doc, op.id, op.newText);
		else if (op.type == 2) 
			idxDel(doc, op.id, op.oldText);
		else {
			DynamicArray<string> oldWords, newWords;
			uniquewords(op.oldText, oldWords);
			uniquewords(op.newText, newWords);
			FileLine post;
			post.file = doc->id;
			post.line = op.id;
			for (int j = 0; j < oldWords.size(); j++) 
				if (!exists(newWords, oldWords[j]))
					index.remove(oldWords[j], post);
			for (int j = 0; j < newWords.size(); j++)
				if (!exists(oldWords, newWords[j])) index.insert(newWords[j], post);
		}
	}
}

void Engine::Search(const string& queryArg) {
	string term = queryArg;
	bool isPrefix = false;
	if (!term.empty() && term[term.size() - 1] == '*') {
		isPrefix = true;
		term.erase(term.size() - 1);
	}

	bool validQuery = !term.empty();
	for (int i = 0; i < (int)term.size(); i++) {
		if (!isCharacter(term[i])) validQuery = false;
	}
	if (!validQuery) {
		LF.printerr("search takes one word or a prefix ending in *");
		return;
	}

	term = lower(term);
	int liveDocs = 0, bloomPassed = 0;
	for (int i = 0; i < docs.size(); i++) {
		if (docs[i]->inBin) continue;
		liveDocs++;
		if (!isPrefix && docs[i]->head->bloom->test(term)) bloomPassed++;
	}

	DynamicArray<FileLine> postings;
	if (isPrefix) {
		index.scanPrefix(term, postings);
		stableSort(postings, sortFileLineingsAsc);
	}
	else {
		if (bloomPassed == 0) {
			LF.print_wline("no matches");
			return;
		}
		DynamicArray<FileLine>* bucket = index.get(term);
		if (bucket) {
			for (int i = 0; i < bucket->size(); i++) postings.push((*bucket)[i]);
		}
	}

	int matchCount = 0, docCount = 0;
	unsigned int prevDocId = 0;
	DynamicArray<string> linesOut;

	for (int i = 0; i < postings.size(); i++) {
		if (i > 0 && cmpFileLine(postings[i], postings[i - 1]) == 0) continue;
		Doc** docPtr = docById.find(postings[i].file);
		if (!docPtr || (*docPtr)->inBin) continue;
		Doc* doc = *docPtr;
		if (!isPrefix && !doc->head->bloom->test(term)) continue;

		AvlNode* lineNode = doc->tree.find(postings[i].line);
		if (!lineNode) continue;

		linesOut.push(display(doc) + ":" + LF.stringifynum(doc->tree.rank(lineNode)) + " [" + lineNode->author + "] " + lineNode->text);
		matchCount++;
		if (doc->id != prevDocId || docCount == 0) {
			docCount++;
			prevDocId = doc->id;
		}
	}

	if (matchCount == 0) {
		LF.print_wline("no matches");
		return;
	}

	for (int i = 0; i < linesOut.size(); i++) LF.print_wline(linesOut[i]);
	LF.print_wline(LF.stringifynum(matchCount) + (matchCount == 1 ? " match" : " matches") +
		" in " + LF.plural(docCount, "document") + " (bloom: " +
		(isPrefix ? string("skipped for prefix queries") : LF.stringifynum(bloomPassed) + " of " + LF.stringifynum(liveDocs) + " documents passed") + ")");
}

void Engine::Backlinks() {
	if (!activedoc) {
		LF.printerr("no document is open"); return; }

	GraphNode* graphNode = docgraph.get(activedoc->id);
	if (!graphNode) return;

	for (int i = 0; i < graphNode->in[0].size(); i++) {
		Doc** srcDoc = docById.find(graphNode->in[0][i].other);
		if (srcDoc)
			LF.print_wline(display(*srcDoc));
	}
}

void Engine::Related(const string& hopsStr) {
	int maxHops;
	if (!integerr(hopsStr, maxHops) || maxHops < 1) { LF.usage("related <h>"); return; }
	if (!activedoc) { LF.printerr("no document is open"); return; }

	HashMap<unsigned long long, char, HId> visited;
	CircularQueue<Doc*> queue;
	CircularQueue<int> depths;
	visited.put(activedoc->id, 1);
	queue.push(activedoc);
	depths.push(0);

	while (queue.size() > 0) {
		Doc* currDoc = queue.pop();
		int currDepth = depths.pop();
		if (currDepth >= maxHops) continue;

		GraphNode* graphNode = docgraph.get(currDoc->id);
		if (!graphNode) continue;

		for (int i = 0; i < graphNode->out[0].size(); i++) {
			unsigned int nextId = graphNode->out[0][i].other;
			if (visited.find(nextId)) continue;
			Doc** nextDoc = docById.find(nextId);
			if (!nextDoc) continue;

			visited.put(nextId, 1);
			LF.print_wline(LF.stringifynum(currDepth + 1) + " " + display(*nextDoc));
			queue.push(*nextDoc);
			depths.push(currDepth + 1);
		}
	}
}

void Engine::Broken() {
	for (int i = 0; i < docs.size(); i++) {
		Doc* doc = docs[i];
		if (doc->inBin) continue;
		GraphNode* graphNode = docgraph.get(doc->id);
		if (!graphNode) continue;

		for (int kind = 0; kind < 2; kind++)
			for (int j = 0; j < graphNode->unres[kind].size(); j++) 
				LF.print_wline(display(doc) + " -> " + display(graphNode->unres[kind][j].path) + (kind ? " (embed)" : " (link)"));
	}
}

void Engine::Orphans() {
	for (int i = 0; i < docs.size(); i++) {
		if (docs[i]->inBin) continue;
		GraphNode* graphNode = docgraph.get(docs[i]->id);
		if (graphNode && graphNode->in[0].empty())
			LF.print_wline(display(docs[i]));
	}
}

bool Engine::buildDocShingles(Doc* doc, Sh& out) {
	DynamicArray<string> allTokens, lineTokens;
	for (AvlNode* node = doc->tree.first(); node; node = AVLTree::next(node)) {
		cleanstring(node->text, lineTokens);
		for (int j = 0; j < lineTokens.size(); j++) allTokens.push(lineTokens[j]);
	}
	if (allTokens.size() < 3) return false;
	out.d = doc;
	out.set = allocate<HashMap<string, char, HStr>>();
	out.list = allocate<DynamicArray<string>>();
	for (int j = 0; j + 2 < allTokens.size(); j++) {
		string shingle = allTokens[j] + " " + allTokens[j + 1] + " " + allTokens[j + 2];
		if (!out.set->find(shingle)) {
			out.set->put(shingle, 1);
			out.list->push(shingle);
		}
	}
	out.n = out.list->size();
	out.bf = new Bloom((unsigned int)(10 * out.n), 7);
	track::made++;
	for (int j = 0; j < out.n; j++) {
		out.bf->add((*out.list)[j]);
	}
	return true;
}

void Engine::freeShingleList(DynamicArray<Sh>& shList) {
	for (int i = 0; i < shList.size(); i++) {
		deallocate<>(shList[i].bf);
		deallocate<>(shList[i].set);
		deallocate<>(shList[i].list);
	}
}

void Engine::Similar(DynamicArray<string>& args) {
	int topK, thresholdPct = 80;
	if (!integerr(args[1], topK) || topK < 1 ||
		(args.size() > 2 && (!integerr(args[2], thresholdPct) || thresholdPct > 100))) {
		LF.usage("similar <k> [percent]");
		return;
	}
	DynamicArray<Sh> shList;
	for (int i = 0; i < docs.size(); i++) {
		if (docs[i]->inBin) continue;
		Sh entry;
		if (buildDocShingles(docs[i], entry)) shList.push(entry);
	}
	MinHeap topPairs(topK);
	int pairOrder = 0;
	for (int i = 0; i < shList.size(); i++) {
		for (int j = i + 1; j < shList.size(); j++) {
			pairOrder++;
			long bloomAB, bloomBA, exactAB, exactBA;
			pairCounts(shList[i], shList[j], bloomAB, bloomBA, exactAB, exactBA);
			double score = pickFrac(bloomAB, shList[i].n, bloomBA, shList[j].n);
			if (score < thresholdPct / 100.0) continue;
			HeapItem item;
			item.score = score;
			item.visit = pairOrder;
			item.arr = i;
			item.b = j;
			topPairs.offer(item);
		}
	}
	if (topPairs.h.size() == 0) {
		LF.print_wline("no pairs at or above " + LF.stringifynum(thresholdPct) + "%");
	}
	else {
		DynamicArray<HeapItem> ranked;
		while (topPairs.h.size() > 0) ranked.push(topPairs.popMin());
		LF.print_wline("rank A B bloom exact note");
		for (int r = ranked.size() - 1, rank = 1; r >= 0; r--, rank++) {
			Sh& docA = shList[ranked[r].arr];
			Sh& docB = shList[ranked[r].b];
			long bloomAB, bloomBA, exactAB, exactBA;
			pairCounts(docA, docB, bloomAB, bloomBA, exactAB, exactBA);
			long bNum, bDen, eNum, eDen;
			pickPair(bloomAB, docA.n, bloomBA, docB.n, bNum, bDen);
			pickPair(exactAB, docA.n, exactBA, docB.n, eNum, eDen);
			string row = LF.stringifynum(rank) + " " + display(docA.d) + " " + display(docB.d) + " " +
				LF.stringifynum(nearestperc(bNum, bDen)) + "% " + LF.stringifynum(nearestperc(eNum, eDen)) + "%";
			DynamicArray<CommitNode*> listA, listB;
			CommitNode* lca = nullptr;
			int stampA = 0, stampB = 0;
			dag.findLCA(docA.d->head, docB.d->head, lca, listA, listB, stampA, stampB);
			if (lca) row += " fork-related (LCA " + LF.cid(lca->num) + ")";
			LF.print_wline(row);
		}
	}
	freeShingleList(shList);
}

void Engine::pairCounts(Sh& docA, Sh& docB, long& bloomAB, long& bloomBA, long& exactAB, long& exactBA) {
	bloomAB = 0;
	bloomBA = 0;
	exactAB = 0;
	exactBA = 0;

	for (int i = 0; i < docA.n; i++) {
		if (docB.bf->test((*docA.list)[i])) bloomAB++;
		if (docB.set->find((*docA.list)[i])) exactAB++;
	}
	for (int i = 0; i < docB.n; i++) {
		if (docA.bf->test((*docB.list)[i])) bloomBA++;
		if (docA.set->find((*docB.list)[i])) exactBA++;
	}
}

bool Engine::blockedWordOk(const string& word) {
	if (word.empty()) return false;
	for (int i = 0; i < (int)word.size(); i++) {
		if (!isCharacter(word[i])) return false;
	}
	return true;
}

bool Engine::isBlockedTok(const string& token) {
	if (!bl.allPositive(token)) {
		avoided++;
		return false;
	}
	return blocked.find(token) != nullptr;
}

void Engine::warnText(int lineNum, const string& text) {
	DynamicArray<string> tokens, alreadyWarned;
	cleanstring(text, tokens);
	for (int i = 0; i < tokens.size(); i++) 
		if (isBlockedTok(tokens[i]) && !exists(alreadyWarned, tokens[i])) {
			alreadyWarned.push(tokens[i]);
			LF.print_wline("warning: line " + LF.stringifynum(lineNum) + " contains blocked word \"" + tokens[i] + "\"");
	}
}

void Engine::Block(const string& rawWord) {
	string word = lower(rawWord);
	if (!blockedWordOk(word)) { LF.printerr("a blocked word may contain only letters and digits"); return; }
	if (blocked.find(word)) { LF.printerr(word + " is already blocked"); return; }
	blocked.put(word, 1);
	bl.inc(word);
	LF.print_wline("blocked " + word);
}

void Engine::Unblock(const string& rawWord) {
	string word = lower(rawWord);
	if (!blocked.find(word)) { LF.printerr(word + " is not blocked"); return; }
	blocked.erase(word);
	bl.dec(word);
	LF.print_wline("unblocked " + word);
}

void Engine::Blocked() {
	DynamicArray<string> words;
	for (int i = 0; i < blocked.nb; i++) 
		for (HashMap<string, char, HStr>::Node* node = blocked.b[i]; node; node = node->next) 
			words.push(node->key);
	stableSort(words, sortWordsAsc);
	for (int i = 0; i < words.size(); i++) LF.print_wline(words[i]);
	LF.print_wline("exact lookups avoided: " + LF.stringifynum(avoided));
}

void Engine::Fptest(const string& kind, const string& mStr, const string& kStr, const string& nStr) {
	int m, k, n;
	bool isCounting = (kind == "counting");
	if ((kind != "bloom" && !isCounting) || !integerr(mStr, m) || !integerr(kStr, k) || !integerr(nStr, n) ||
		m < 1 || k < 1 || n < 0 || m > 20000000 || k > 64) {
		LF.usage("fptest <bloom|counting> <m> <k> <n>");
		return;
	}
	int falsePositives = 0, saturatedCount = 0;
	if (isCounting) {
		CountingBloom filter((unsigned int)m, (unsigned int)k);
		for (int i = 0; i < n; i++) filter.inc("w" + LF.stringifynum(i));
		for (int i = 0; i < 10000; i++) {
			if (filter.allPositive("x" + LF.stringifynum(i))) falsePositives++;
		}
		saturatedCount = filter.saturated();
	}
	else {
		Bloom filter((unsigned int)m, (unsigned int)k);
		for (int i = 0; i < n; i++) filter.add("w" + LF.stringifynum(i));
		for (int i = 0; i < 10000; i++) {
			if (filter.test("x" + LF.stringifynum(i))) falsePositives++;
		}
	}
	double expectedPct = bloomFalsePositiveRate(m, k, n);
	char expectedBuf[64], measuredBuf[64];
	snprintf(expectedBuf, sizeof expectedBuf, "%.2f%%", expectedPct);
	snprintf(measuredBuf, sizeof measuredBuf, "%.2f%%", falsePositives / 100.0);
	LF.print_wline("fptest " + kind + " m=" + LF.stringifynum(m) + " k=" + LF.stringifynum(k) + " n=" + LF.stringifynum(n));
	LF.print_wline(string("formula : ") + expectedBuf + " (1 - e^(-kn/m))^k");
	LF.print_wline(string("measured : ") + measuredBuf + " (" + LF.stringifynum(falsePositives) + " of 10000 queries answered \"probably present\")");
	if (isCounting) {
		LF.print_wline("counters saturated at 15: " + LF.stringifynum(saturatedCount));
	}
}
