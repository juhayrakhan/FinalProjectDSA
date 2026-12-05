#pragma once
#pragma once
#include "bloom.h"
#include "circularqueue.h"
#include "dynamicarray.h"
#include "hash.h"
#include "stack.h"
#include "avl.h"
#include "../engine/tracker.h"
#include "../engine/utilityfuncs.h"
#include <string>
using namespace std;

const int OP_INS = 0, OP_DEL = 1, OP_EDIT = 2;

struct Operation {
	int type;
	unsigned long long id, anchor;
	string oldText, newText;
	string originalauthor, currentauthor;
	Operation() : type(0), id(0), anchor(0) {}
};

struct CommitNode {
	unsigned int num;
	CommitNode* p1, * p2;
	int clock, depth;
	CircularQueue<Operation> ops;
	Bloom* bloom;
	int refs;
	int markA, markB, chk;
	CommitNode() : num(0), p1(0), p2(0), clock(0), depth(0), bloom(0), refs(0), markA(0), markB(0), chk(0) {}
	~CommitNode() { deallocate(bloom); }
};

class CommitDAG {
	HashMap<unsigned long long, CommitNode*, HId> commits;
	unsigned int nextCommit;
	int stampCtr;
	unsigned int bloomM, bloomK;

public:
	void retain(CommitNode* c) { if (c) c->refs++; }
	CommitDAG(unsigned int m = 32768, unsigned int k = 3)
		: nextCommit(0), stampCtr(0), bloomM(m), bloomK(k) {
	}

	~CommitDAG() {
		for (int i = 0; i < commits.nb; i++) {
			for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next) {
				deallocate(x->val);
			}
		}
	}

	CommitNode* create(CommitNode* p1, CommitNode* p2, int tick) {
		CommitNode* c = allocate<CommitNode>();
		c->num = ++nextCommit;
		c->p1 = p1;
		c->p2 = p2;
		c->clock = tick;
		c->depth = p1 ? 1 + max(p1->depth, p2 ? p2->depth : 0) : 0;
		c->bloom = new Bloom(bloomM, bloomK);
		track::made++;
		if (p1) c->bloom->copyFrom(*p1->bloom);
		if (p2) c->bloom->orWith(*p2->bloom);
		if (p1) p1->refs++;
		if (p2) p2->refs++;
		commits.put(c->num, c);
		return c;
	}

	void release(CommitNode* c) {
		if (!c) return;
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

	CommitNode* find(unsigned int num) const {
		CommitNode** p = commits.find(num);
		return p ? *p : nullptr;
	}

	int stampAncestors(CommitNode* head, int which, DynamicArray<CommitNode*>* outList) {
		int st = ++stampCtr;
		Stack<CommitNode*> s;
		s.push(head);
		while (!s.empty()) {
			CommitNode* c = s.pop();
			int& m = which ? c->markB : c->markA;
			if (m == st) continue;
			m = st;
			if (outList) outList->push(c);
			if (c->p1) s.push(c->p1);
			if (c->p2) s.push(c->p2);
		}
		return st;
	}

	void findLCA(CommitNode* headA, CommitNode* headB, CommitNode*& lca,
		DynamicArray<CommitNode*>& listA, DynamicArray<CommitNode*>& listB, int& stampA, int& stampB) {
		stampA = stampAncestors(headA, 0, &listA);
		stampB = stampAncestors(headB, 1, &listB);
		lca = nullptr;
		for (int i = 0; i < listA.size(); i++) {
			CommitNode* c = listA[i];
			if (c->markB != stampB) continue;
			if (!lca || c->depth > lca->depth || (c->depth == lca->depth && c->num < lca->num)) {
				lca = c;
			}
		}
	}

	void applyOpForward(AVLTree& t, const Operation& o) {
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

	void applyOpInverse(AVLTree& t, const Operation& o) {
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

	void replay(CommitNode* head, AVLTree& targetTree) {
		Stack<CommitNode*> s;
		for (CommitNode* c = head; c; c = c->p1) s.push(c);
		while (!s.empty()) {
			CommitNode* c = s.pop();
			for (int i = 0; i < c->ops.size(); i++) {
				applyOpForward(targetTree, c->ops.get(i));
			}
		}
	}

	void resetCheckCounts() {
		for (int i = 0; i < commits.nb; i++)
			for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next)
				x->val->chk = 0;
	}

	bool verifyStructure(LogFuncs& LF, string& failName, string& failDetail) const {
		for (int i = 0; i < commits.nb; i++) {
			for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next) {
				CommitNode* c = x->val;
				int want = c->p1 ? 1 + max(c->p1->depth, c->p2 ? c->p2->depth : 0) : 0;
				if (c->depth != want) {
					failName = "dag-depth";
					failDetail = LF.cid(c->num) + " has depth " + LF.stringifynum(c->depth) + ", expected " + LF.stringifynum(want);
					return false;
				}
				if (c->p1) c->p1->chk++;
				if (c->p2) c->p2->chk++;
			}
		}
		return true;
	}

	bool verifyRefCounts(LogFuncs& LF, string& failName, string& failDetail) const {
		for (int i = 0; i < commits.nb; i++) {
			for (HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i]; x; x = x->next) {
				if (x->val->refs != x->val->chk) {
					failName = "dag-refcount";
					failDetail = LF.cid(x->val->num) + " has count " + LF.stringifynum(x->val->refs) + ", expected " + LF.stringifynum(x->val->chk);
					return false;
				}
			}
		}
		return true;
	}

};
