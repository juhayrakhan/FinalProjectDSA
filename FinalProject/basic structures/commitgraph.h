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
	void retain(CommitNode* c) {
		if (c != nullptr) c->refs = c->refs + 1;
	}
	CommitDAG(unsigned int m = 32768, unsigned int k = 3)
		: nextCommit(0), stampCtr(0), bloomM(m), bloomK(k) {}

	~CommitDAG() {
		int i = 0;
		while (i < commits.nb) {
			HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i];
			while (x != nullptr) {
				deallocate(x->val);
				x = x->next;
			}
			i++;
		}
	}

	CommitNode* create(CommitNode* p1, CommitNode* p2, int tick) {
		CommitNode* c = allocate<CommitNode>();
		nextCommit++;
		c->num = nextCommit;
		c->p1 = p1;
		c->p2 = p2;
		c->clock = tick;
		c->depth = 0;
		if (p1 != nullptr) {
			int deeper = p1->depth;
			if (p2 != nullptr && p2->depth > deeper) deeper = p2->depth;
			c->depth = deeper + 1;
		}
		c->bloom = new Bloom(bloomM, bloomK);
		track::made++;
		if (p1 != nullptr) {
			c->bloom->copyFrom(*p1->bloom);
			p1->refs++;
		}
		if (p2 != nullptr) {
			c->bloom->orWith(*p2->bloom);
			p2->refs++;
		}
		commits.put(c->num, c);
		return c;
	}

	void release(CommitNode* c) {
		if (c == nullptr) return;
		Stack<CommitNode*> s;
		s.push(c);
		while (!s.empty()) {
			CommitNode* x = s.pop();
			x->refs--;
			if (x->refs > 0) continue;
			if (x->p1 != nullptr) s.push(x->p1);
			if (x->p2 != nullptr) s.push(x->p2);
			commits.erase(x->num);
			deallocate(x);
		}
	}

	CommitNode* find(unsigned int num) const {
		CommitNode** p = commits.find(num);
		if (p == nullptr) return nullptr;
		return *p;
	}

	int stampAncestors(CommitNode* head, int which, DynamicArray<CommitNode*>* outList) {
		stampCtr++;
		int st = stampCtr;
		Stack<CommitNode*> s;
		s.push(head);
		while (!s.empty()) {
			CommitNode* c = s.pop();
			int& m = (which == 0) ? c->markA : c->markB;
			if (m == st) continue;
			m = st;
			if (outList != nullptr) outList->push(c);
			if (c->p1 != nullptr) s.push(c->p1);
			if (c->p2 != nullptr) s.push(c->p2);
		}
		return st;
	}

	void findLCA(CommitNode* headA, CommitNode* headB, CommitNode*& lca,
		DynamicArray<CommitNode*>& listA, DynamicArray<CommitNode*>& listB, int& stampA, int& stampB) {
		stampA = stampAncestors(headA, 0, &listA);
		stampB = stampAncestors(headB, 1, &listB);
		lca = nullptr;
		int i = 0;
		while (i < listA.size()) {
			CommitNode* c = listA[i];
			i++;
			if (c->markB != stampB) continue;
			if (lca == nullptr) lca = c;
			else if (c->depth > lca->depth) lca = c;
			else if (c->depth == lca->depth && c->num < lca->num) lca = c;
		}
	}

	void applyOpForward(AVLTree& t, const Operation& o) {
		if (o.type == OP_INS) {
			AvlNode* a = 0;
			if (o.anchor != 0) a = t.find(o.anchor);
			if (o.anchor != 0 && a == 0) a = t.last();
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
			AvlNode* a = 0;
			if (o.anchor != 0) a = t.find(o.anchor);
			if (o.anchor != 0 && a == 0) a = t.last();
			t.insertAfter(a, o.id, o.oldText, o.originalauthor);
		}
		else {
			AvlNode* n = t.find(o.id);
			if (n) { n->text = o.oldText; n->author = o.originalauthor; }
		}
	}

	void replay(CommitNode* head, AVLTree& targetTree) {
		Stack<CommitNode*> s;
		CommitNode* walk = head;
		while (walk != nullptr) {
			s.push(walk);
			walk = walk->p1;
		}
		while (!s.empty()) {
			CommitNode* c = s.pop();
			for (int i = 0; i < c->ops.size(); i++) {
				applyOpForward(targetTree, c->ops.get(i));
			}
		}
	}

	void resetCheckCounts() {
		int i = 0;
		while (i < commits.nb) {
			HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i];
			while (x != nullptr) {
				x->val->chk = 0;
				x = x->next;
			}
			i++;
		}
	}

	bool verifyStructure(LogFuncs& LF, string& failName, string& failDetail) const {
		int i = 0;
		while (i < commits.nb) {
			HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i];
			while (x != nullptr) {
				CommitNode* c = x->val;
				int want = 0;
				if (c->p1 != nullptr) {
					int deeper = c->p1->depth;
					if (c->p2 != nullptr && c->p2->depth > deeper) deeper = c->p2->depth;
					want = deeper + 1;
				}
				if (c->depth != want) {
					failName = "dag-depth";
					failDetail = LF.cid(c->num) + " has depth " + LF.stringifynum(c->depth) + ", expected " + LF.stringifynum(want);
					return false;
				}
				if (c->p1 != nullptr) c->p1->chk++;
				if (c->p2 != nullptr) c->p2->chk++;
				x = x->next;
			}
			i++;
		}
		return true;
	}

	bool verifyRefCounts(LogFuncs& LF, string& failName, string& failDetail) const {
		int i = 0;
		while (i < commits.nb) {
			HashMap<unsigned long long, CommitNode*, HId>::Node* x = commits.b[i];
			while (x != nullptr) {
				if (x->val->refs != x->val->chk) {
					failName = "dag-refcount";
					failDetail = LF.cid(x->val->num) + " has count " + LF.stringifynum(x->val->refs) + ", expected " + LF.stringifynum(x->val->chk);
					return false;
				}
				x = x->next;
			}
			i++;
		}
		return true;
	}

};