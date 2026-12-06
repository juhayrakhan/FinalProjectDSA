#include "engine.h"
using namespace std;

/// complete 

void Engine::finishCheck() {
	LF.print_wline("invariants: all ok (checked after " + LF.stringifynum(checkCount) + " commands)");
	checkOn = false;
	checkCount = 0;
}

void Engine::Check(const string& mode) {
	if (mode == "on") { checkOn = true; checkCount = 0; }
	else if (mode == "off") finishCheck();
	else LF.usage("check on|off");
}

bool Engine::fail(const string& invariantName, const string& detail) {
	cout << "INVARIANT FAILED: " << invariantName << ": " << detail << "\n";
	halted = true;
	checkOn = false;
	return false;
}

bool Engine::runCheck() {
	DynamicArray<AVLTree*> savedTrees;
	DynamicArray<char> isTempTree;

	for (int i = 0; i < docs.size(); i++) {
		Doc* doc = docs[i];
		if (doc->staged.size() == 0) {
			savedTrees.push(&doc->tree);
			isTempTree.push(0);
		}
		else {
			AVLTree* replayed = allocate<AVLTree>();
			dag.replay(doc->head, *replayed);
			savedTrees.push(replayed);
			isTempTree.push(1);
		}
	}

	bool passed = checkInner(savedTrees);
	for (int i = 0; i < savedTrees.size(); i++) {
		if (isTempTree[i]) deallocate(savedTrees[i]);
	}
	return passed;
}

bool Engine::checkTreesAndDag() {
	string why;
	for (int i = 0; i < docs.size(); i++) {
		if (!docs[i]->tree.verify(why)) {
			int sep = (int)why.find('|');
			return fail(why.substr(0, sep), docs[i]->node->name + ", " + why.substr(sep + 1));
		}
	}

	string failName, failDetail;
	dag.resetCheckCounts();
	if (!dag.verifyStructure(LF, failName, failDetail)) return fail(failName, failDetail);

	for (int i = 0; i < docs.size(); i++) {
		if (dag.find(docs[i]->head->num) != docs[i]->head) {
			return fail("dag-head", docs[i]->node->name + " head does not exist");
		}
		docs[i]->head->chk++;
	}
	return dag.verifyRefCounts(LF, failName, failDetail) ? true : fail(failName, failDetail);
}

bool Engine::checkInvertedIndex(DynamicArray<AVLTree*>& savedTrees) {
	string why;
	if (!index.verify(why)) return fail("bplus-structure", why);

	// Forward check: every distinct saved token has a B+ tree posting
	for (int i = 0; i < docs.size(); i++) {
		Doc* doc = docs[i];
		DynamicArray<string> words;
		for (AvlNode* line = savedTrees[i]->first(); line; line = AVLTree::next(line)) {
			uniquewords(line->text, words);
			for (int j = 0; j < words.size(); j++) {
				DynamicArray<FileLine>* bucket = index.get(words[j]);
				bool found = false;
				if (bucket) {
					for (int q = 0; q < bucket->size(); q++) {
						if ((*bucket)[q].file == doc->id && (*bucket)[q].line == line->id) found = true;
					}
				}
				if (!found) {
					return fail("index-missing", doc->node->name + " " + LF.lid(line->id) + " lacks a posting for '" + words[j] + "'");
				}
			}
		}
	}

	// Reverse check: every B+ tree posting points to a live document and line containing that word
	for (BNode* leaf = index.firstLeaf(); leaf; leaf = leaf->next) {
		for (int i = 0; i < leaf->nk; i++) {
			for (int j = 0; j < leaf->post[i]->size(); j++) {
				FileLine& post = (*leaf->post[i])[j];
				int docIdx = -1;
				for (int q = 0; q < docs.size(); q++) {
					if (docs[q]->id == post.file) docIdx = q;
				}
				if (docIdx < 0) {
					return fail("index-doc", "posting of '" + leaf->keys[i] + "' names a deleted document F" + LF.stringifynum(post.file));
				}
				AvlNode* lineNode = savedTrees[docIdx]->find(post.line);
				if (!lineNode) {
					return fail("index-line", "posting of '" + leaf->keys[i] + "' names " + LF.lid(post.line) + " which is not in " + docs[docIdx]->node->name);
				}
				DynamicArray<string> words;
				uniquewords(lineNode->text, words);
				if (!exists(words, leaf->keys[i])) {
					return fail("index-token", LF.lid(post.line) + " does not contain '" + leaf->keys[i] + "'");
				}
			}
		}
	}
	return true;
}

bool Engine::checkBloomFilters(DynamicArray<AVLTree*>& savedTrees) {
	for (int i = 0; i < docs.size(); i++) {
		if (docs[i]->inBin) continue;
		DynamicArray<string> words;
		for (AvlNode* line = savedTrees[i]->first(); line; line = AVLTree::next(line)) {
			cleanstring(line->text, words);
			for (int j = 0; j < words.size(); j++) {
				if (!docs[i]->head->bloom->test(words[j])) {
					return fail("bloom-false-negative", docs[i]->node->name + " head filter misses '" + words[j] + "'");
				}
			}
		}
	}
	return true;
}

bool Engine::checkGraphs(DynamicArray<AVLTree*>& savedTrees) {
	DynamicArray<unsigned int> liveIds;
	for (int i = 0; i < docs.size(); i++) {
		Doc* doc = docs[i];
		GraphNode* graphNode = docgraph.get(doc->id);
		if (!graphNode) return fail("graph-vertex", doc->node->name + " missing from graph");
		if (!doc->inBin) liveIds.push(doc->id);

		for (int kind = 0; kind < 2; kind++) {
			if (doc->inBin) {
				if (graphNode->out[kind].size() || graphNode->in[kind].size() || graphNode->unres[kind].size()) {
					return fail("graph-bin", doc->node->name + " is in the bin but has graph entries");
				}
				continue;
			}

			DynamicArray<Delta> expected;
			for (AvlNode* line = savedTrees[i]->first(); line; line = AVLTree::next(line)) {
				textDeltas(doc, line->text, 1, expected);
			}

			int expectedCount = 0;
			for (int j = 0; j < expected.size(); j++) {
				if (expected[j].k != kind) continue;
				expectedCount++;
				Doc* targetDoc = getdoc(expected[j].path);
				bool matched = false;
				if (targetDoc) {
					if (docgraph.hasEdge(doc->id, targetDoc->id, kind)) {
						for (int e = 0; e < graphNode->out[kind].size(); e++) {
							if (graphNode->out[kind][e].other == targetDoc->id && graphNode->out[kind][e].count == expected[j].d) {
								matched = true;
							}
						}
					}
					else if (kind == 1 && docgraph.unresolvedCount(doc->id, kind, expected[j].path) == expected[j].d) {
						matched = true;
					}
				}
				else {
					matched = (docgraph.unresolvedCount(doc->id, kind, expected[j].path) == expected[j].d);
				}
				if (!matched) {
					return fail(kind ? "embed-graph" : "link-graph", doc->node->name + " -> " + expected[j].path + " differs from the rebuilt graph");
				}
			}

			if (graphNode->out[kind].size() + graphNode->unres[kind].size() != expectedCount) {
				return fail(kind ? "embed-graph" : "link-graph", doc->node->name + " has entries that the saved text does not explain");
			}
		}
	}

	if (docgraph.hasAnyCycle(liveIds)) {
		return fail("embed-cycle", "the embed graph has a cycle");
	}
	return true;
}

bool Engine::checkBlocklist() {
	for (unsigned int i = 0; i < bl.m; i++) {
		if (bl.c[i] > 15) return fail("blocklist-counter", "a counter is above 15");
	}
	for (int i = 0; i < blocked.nb; i++) {
		for (HashMap<string, char, HStr>::Node* node = blocked.b[i]; node; node = node->next) {
			if (!bl.allPositive(node->key)) {
				return fail("blocklist-counter", "blocked word '" + node->key + "' has a zero counter");
			}
		}
	}
	return true;
}

bool Engine::checkInner(DynamicArray<AVLTree*>& savedTrees) {
	if (!checkTreesAndDag()) return false;
	if (!checkInvertedIndex(savedTrees)) return false;
	if (!checkBloomFilters(savedTrees)) return false;
	if (!checkGraphs(savedTrees)) return false;
	return checkBlocklist();
}