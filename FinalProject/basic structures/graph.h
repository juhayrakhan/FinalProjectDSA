#pragma once
#include "../basic structures/dynamicarray.h"
#include "../basic structures/circularqueue.h"
#include "../basic structures/stack.h"
#include "../basic structures/hash.h"
#include <string>
using namespace std;

/// complete 

struct Edge {
	unsigned int other; int count;
	Edge(): other(0), count(0) {}
};
struct Unres {
	string path; int count;
	Unres(): path(""), count(0){}
};

struct GraphNode {
	DynamicArray<Edge> out[2], in[2];
	DynamicArray<Unres> unres[2];
	int visit;
	unsigned int parent;
	GraphNode():  visit(0), parent(0){}
};

class Graph {
	HashMap<unsigned int, GraphNode*, HId> nodes;
	int visitCtr = 0;

	static Edge* findEdge(DynamicArray<Edge>& edges, unsigned int other) {
		int pos = 0;
		while (pos < edges.size()) {
			if (edges[pos].other == other) return &edges[pos];
			pos++;
		}
		return nullptr;
	}
	static void dropEdge(DynamicArray<Edge>& edges, unsigned int other) {
		int pos = 0;
		while (pos < edges.size()) {
			if (edges[pos].other == other) {
				edges.removeAt(pos);
				return;
			}
			pos++;
		}
	}
	static void bump(DynamicArray<Edge>& edges, unsigned int other, int delta) {
		Edge* found = findEdge(edges, other);
		if (found == nullptr) {
			if (delta > 0) {
				Edge fresh;
				fresh.other = other;
				fresh.count = delta;
				edges.push(fresh);
			}
		}
		else {
			found->count = found->count + delta;
			if (found->count <= 0) dropEdge(edges, other);
		}
	}

public:

	~Graph() {
		int bucket = 0;
		while (bucket < nodes.nb) {
			HashMap<unsigned int, GraphNode*, HId>::Node* cur = nodes.b[bucket];
			while (cur != nullptr) {
				deallocate(cur->val);
				cur = cur->next;
			}
			bucket++;
		}
	}
	void addVertex(unsigned int docId) {
		if (nodes.find(docId) == nullptr) {
			nodes.put(docId, allocate<GraphNode>());
		}
	}
	void removeVertex(unsigned int docId) {
		GraphNode** slot = nodes.find(docId);
		if (slot != nullptr) {
			deallocate(*slot);
			nodes.erase(docId);
		}
	}
	GraphNode* get(unsigned int docId) const {
		GraphNode** slot = nodes.find(docId);
		if (slot == nullptr) return nullptr;
		return *slot;
	}
	bool hasEdge(unsigned int src, unsigned int dst, int kind) const {
		GraphNode* srcNode = get(src);
		if (srcNode == nullptr) return false;
		return findEdge(srcNode->out[kind], dst) != nullptr;
	}
	void addEdge(unsigned int src, unsigned int dst, int kind, int delta) {
		GraphNode* srcNode = get(src);
		GraphNode* dstNode = get(dst);
		if (srcNode == nullptr || dstNode == nullptr) return;
		bump(srcNode->out[kind], dst, delta);
		bump(dstNode->in[kind], src, delta);
	}

	void addUnresolved(unsigned int src, int kind, const string& absPath, int delta) {
		GraphNode* srcNode = get(src);
		if (srcNode == nullptr) return;
		DynamicArray<Unres>& entries = srcNode->unres[kind];
		int pos = 0;
		while (pos < entries.size()) {
			if (entries[pos].path == absPath) {
				entries[pos].count = entries[pos].count + delta;
				if (entries[pos].count <= 0) entries.removeAt(pos);
				return;
			}
			pos++;
		}
		if (delta > 0) {
			Unres item;
			item.path = absPath;
			item.count = delta;
			entries.push(item);
		}
	}

	int unresolvedCount(unsigned int src, int kind, const string& absPath) const {
		GraphNode* srcNode = get(src);
		if (srcNode == nullptr) return 0;
		int pos = 0;
		while (pos < srcNode->unres[kind].size()) {
			if (srcNode->unres[kind][pos].path == absPath) return srcNode->unres[kind][pos].count;
			pos++;
		}
		return 0;
	}

	bool wouldCreateCycle(unsigned int from, unsigned int to, DynamicArray<unsigned int>& cycleIds) {
		cycleIds.clear();
		if (from == to) {
			cycleIds.push(from);
			return true;
		}
		GraphNode* startNode = get(to);
		if (startNode == nullptr) return false;

		visitCtr++;
		int stamp = visitCtr;
		Stack<unsigned int> pending;
		startNode->visit = stamp;
		startNode->parent = 0;
		pending.push(to);

		bool reached = false;
		while (!pending.empty()) {
			unsigned int curId = pending.pop();
			if (curId == from) {
				reached = true;
				break;
			}
			GraphNode* curNode = get(curId);
			if (curNode == nullptr) continue;
			int pos = curNode->out[1].size() - 1;
			while (pos >= 0) {
				unsigned int nextId = curNode->out[1][pos].other;
				GraphNode* nextNode = get(nextId);
				if (nextNode != nullptr && nextNode->visit != stamp) {
					nextNode->visit = stamp;
					nextNode->parent = curId;
					pending.push(nextId);
				}
				pos--;
			}
		}
		if (!reached) return false;

		unsigned int walk = from;
		while (walk != 0) {
			cycleIds.push(walk);
			GraphNode* walkNode = get(walk);
			if (walkNode == nullptr) walk = 0;
			else walk = walkNode->parent;
		}
		return true;
	}

	void detachVertex(unsigned int docId, const string& docPath) {
		GraphNode* doc = get(docId);
		if (doc == nullptr) return;
		int kind = 0;
		while (kind < 2) {
			int pos = 0;
			while (pos < doc->in[kind].size()) {
				unsigned int srcId = doc->in[kind][pos].other;
				GraphNode* srcNode = get(srcId);
				if (srcNode != nullptr) {
					dropEdge(srcNode->out[kind], docId);
					addUnresolved(srcId, kind, docPath, doc->in[kind][pos].count);
				}
				pos++;
			}
			doc->in[kind].clear();

			pos = 0;
			while (pos < doc->out[kind].size()) {
				GraphNode* tgtNode = get(doc->out[kind][pos].other);
				if (tgtNode != nullptr) dropEdge(tgtNode->in[kind], docId);
				pos++;
			}
			doc->out[kind].clear();
			doc->unres[kind].clear();
			kind++;
		}
	}

	void copyForFork(unsigned int srcId, unsigned int dstId) {
		GraphNode* srcNode = get(srcId);
		GraphNode* dstNode = get(dstId);
		if (srcNode == nullptr || dstNode == nullptr) return;
		int kind = 0;
		while (kind < 2) {
			int pos = 0;
			while (pos < srcNode->out[kind].size()) {
				addEdge(dstId, srcNode->out[kind][pos].other, kind, srcNode->out[kind][pos].count);
				pos++;
			}
			pos = 0;
			while (pos < srcNode->unres[kind].size()) {
				dstNode->unres[kind].push(srcNode->unres[kind][pos]);
				pos++;
			}
			kind++;
		}
	}

	bool dfsColorCycle(unsigned int id, int gray, int black) {
		GraphNode* node = get(id);
		if (node == nullptr) return false;
		node->visit = gray;
		int pos = 0;
		while (pos < node->out[1].size()) {
			unsigned int nextId = node->out[1][pos].other;
			GraphNode* nextNode = get(nextId);
			pos++;
			if (nextNode == nullptr) continue;
			if (nextNode->visit == gray) return true;
			if (nextNode->visit != black && dfsColorCycle(nextId, gray, black)) return true;
		}
		node->visit = black;
		return false;
	}

	bool hasAnyCycle(DynamicArray<unsigned int>& liveIds) {
		int gray = visitCtr + 1;
		int black = visitCtr + 2;
		visitCtr = visitCtr + 2;
		int pos = 0;
		while (pos < liveIds.size()) {
			GraphNode* node = get(liveIds[pos]);
			if (node != nullptr && node->visit != black && dfsColorCycle(liveIds[pos], gray, black))
				return true;
			pos++;
		}
		return false;
	}
};