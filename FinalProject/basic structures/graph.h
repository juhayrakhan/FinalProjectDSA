#pragma once
#include "../basic structures/dynamicarray.h"
#include "../basic structures/circularqueue.h"
#include "../basic structures/stack.h"
#include "../basic structures/hash.h"
#include <string>
using namespace std;

struct Edge { unsigned int other; int count; };
struct Unres { string path; int count; };

struct GraphNode {
    DynamicArray<Edge> out[2], in[2];
    DynamicArray<Unres> unres[2];
    int visit = 0;
    unsigned int parent = 0;
};

class Graph {
    HashMap<unsigned int, GraphNode*, HId> nodes;
    int visitCtr = 0;

    static Edge* findEdge(DynamicArray<Edge>& a, unsigned int other) {
        for (int i = 0; i < a.size(); i++)
            if (a[i].other == other) return &a[i];
        return nullptr;
    }
    static void dropEdge(DynamicArray<Edge>& a, unsigned int other) {
        for (int i = 0; i < a.size(); i++) {
            if (a[i].other == other) {
                a.removeAt(i);
                return;
            }
        }
    }
    static void bump(DynamicArray<Edge>& a, unsigned int other, int delta) {
        Edge* e = findEdge(a, other);
        if (e) {
            e->count += delta;
            if (e->count <= 0) dropEdge(a, other);
        }
        else if (delta > 0) {
            Edge x;
            x.other = other;
            x.count = delta;
            a.push(x);
        }
    }

public:

    ~Graph() {
        for (int i = 0; i < nodes.nb; i++)
            for (HashMap<unsigned int, GraphNode*, HId>::Node* x = nodes.b[i]; x; x = x->next)
                deallocate(x->val);
    }
    void addVertex(unsigned int docId) {
        if (!nodes.find(docId)) {
            nodes.put(docId, allocate<GraphNode>());
        }
    }
    void removeVertex(unsigned int docId) {
        GraphNode** p = nodes.find(docId);
        if (p) {
            deallocate(*p);
            nodes.erase(docId);
        }
    }
    GraphNode* get(unsigned int docId) const {
        GraphNode** p = nodes.find(docId);
        return p ? *p : nullptr;
    }
    bool hasEdge(unsigned int src, unsigned int dst, int k) const {
        GraphNode* s = get(src);
        return s && findEdge(s->out[k], dst) != nullptr;
    }
    void addEdge(unsigned int src, unsigned int dst, int k, int delta) {
        GraphNode* s = get(src);
        GraphNode* t = get(dst);
        if (!s || !t) return;
        bump(s->out[k], dst, delta);
        bump(t->in[k], src, delta);
    }

	void addUnresolved(unsigned int src, int k, const string& absPath, int delta) {
		GraphNode* s = get(src);
		if (!s) return;
		DynamicArray<Unres>& a = s->unres[k];
		for (int i = 0; i < a.size(); i++) {
			if (a[i].path == absPath) {
				a[i].count += delta;
				if (a[i].count <= 0) a.removeAt(i);
				return;
			}
		}
		if (delta > 0) {
			Unres u;
			u.path = absPath;
			u.count = delta;
			a.push(u);
		}
	}

	int unresolvedCount(unsigned int src, int k, const string& absPath) const {
		GraphNode* s = get(src);
		if (!s) return 0;
		for (int i = 0; i < s->unres[k].size(); i++)
			if (s->unres[k][i].path == absPath) return s->unres[k][i].count;
		return 0;
	}

	bool wouldCreateCycle(unsigned int u, unsigned int v, DynamicArray<unsigned int>& cycleIds) {
		cycleIds.clear();
		if (u == v) {
			cycleIds.push(u);
			return true;
		}
		GraphNode* start = get(v);
		if (!start) return false;

		int st = ++visitCtr;
		Stack<unsigned int> s;
		start->visit = st;
		start->parent = 0;
		s.push(v);

		bool found = false;
		while (!s.empty()) {
			unsigned int xId = s.pop();
			if (xId == u) {
				found = true;
				break;
			}
			GraphNode* x = get(xId);
			if (!x) continue;
			for (int i = x->out[1].size() - 1; i >= 0; i--) {
				unsigned int yId = x->out[1][i].other;
				GraphNode* y = get(yId);
				if (y && y->visit != st) {
					y->visit = st;
					y->parent = xId;
					s.push(yId);
				}
			}
		}
		if (!found) return false;

		for (unsigned int cur = u; cur != 0; ) {
			cycleIds.push(cur);
			GraphNode* gn = get(cur);
			cur = gn ? gn->parent : 0;
		}
		return true;
	}

	void detachVertex(unsigned int docId, const string& docPath) {
		GraphNode* d = get(docId);
		if (!d) return;
		for (int k = 0; k < 2; k++) {
			for (int i = 0; i < d->in[k].size(); i++) {
				unsigned int sId = d->in[k][i].other;
				GraphNode* s = get(sId);
				if (!s) continue;
				dropEdge(s->out[k], docId);
				addUnresolved(sId, k, docPath, d->in[k][i].count);
			}
			d->in[k].clear();

			for (int i = 0; i < d->out[k].size(); i++) {
				GraphNode* t = get(d->out[k][i].other);
				if (t) dropEdge(t->in[k], docId);
			}
			d->out[k].clear();
			d->unres[k].clear();
		}
	}

	void copyForFork(unsigned int srcId, unsigned int dstId) {
		GraphNode* s = get(srcId);
		GraphNode* d = get(dstId);
		if (!s || !d) return;
		for (int k = 0; k < 2; k++) {
			for (int i = 0; i < s->out[k].size(); i++)
				addEdge(dstId, s->out[k][i].other, k, s->out[k][i].count);
			for (int i = 0; i < s->unres[k].size(); i++)
				d->unres[k].push(s->unres[k][i]);
		}
	}

	bool dfsColorCycle(unsigned int id, int gray, int black) {
		GraphNode* d = get(id);
		if (!d) return false;
		d->visit = gray;
		for (int i = 0; i < d->out[1].size(); i++) {
			unsigned int tId = d->out[1][i].other;
			GraphNode* t = get(tId);
			if (!t) continue;
			if (t->visit == gray) return true;
			if (t->visit != black && dfsColorCycle(tId, gray, black)) return true;
		}
		d->visit = black;
		return false;
	}

	bool hasAnyCycle(DynamicArray<unsigned int>& liveIds) {
		int gray = visitCtr + 1, black = visitCtr + 2;
		visitCtr += 2;
		for (int i = 0; i < liveIds.size(); i++) {
			GraphNode* d = get(liveIds[i]);
			if (d && d->visit != black && dfsColorCycle(liveIds[i], gray, black))
				return true;
		}
		return false;
	}
};
