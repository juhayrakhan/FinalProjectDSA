
#pragma once
#include<iostream>

#include "dynamicarray.h"
#include "hash.h"
using namespace std;
struct AvlNode {
    unsigned long long id; 
    string text, author;
   AvlNode *left, *right, *parent;
    int height, size;
    AvlNode() {
        left = nullptr;
        right = nullptr;
        parent = nullptr;
        height = 1;
        size = 1;

    }
    AvlNode(unsigned long long i, string t, string a) {
        id = i;
        text = t;
        author = a;
        left = nullptr;
        right = nullptr;
        parent = nullptr;
        height = 1;
        size = 1;
    }
    AvlNode(unsigned long long i, string t, string a,AvlNode* l,AvlNode* r,AvlNode* p) {
        id = i;
        text = t;
        author = a;
        left = l;
        right = r;
        parent = p;
        height = 1;
        size = 1;

    }
};

struct LineTree {
   AvlNode* root;
    HashMap<unsigned long long,AvlNode*, HId> ids;
    LineTree() : root(nullptr) {}
    ~LineTree() { freeRec(root); }

    static void freeRec(AvlNode* n) { 
        if (n==nullptr) return;
    freeRec(n->left);
    freeRec(n->right);
    deallocate(n);
   }
  static  int getHeight(AvlNode* n) 
   {
      return n!=nullptr ? n->height : 0;
  }
    static int getSize(AvlNode* n) 
    { return n!=nullptr ? n->size : 0; }
    static void upd(AvlNode* n) {
        n->height= 1 + getMax(getHeight(n->left), getHeight(n->right));
        n->size = 1 + getSize(n->left) + getSize(n->right);
    }
    int size() const 
    { 
        return root!=nullptr ? root->size : 0; 
    }
   AvlNode* find(unsigned long long id) const
   {AvlNode** x = ids.find(id); 
   return x ? *x : 0;
   }

    // every rotation updates heights, sizes and parent pointers
   AvlNode* leftRotation(AvlNode* x) {
       AvlNode* y = x->right;
        x->right = y->left; 
        if (y->left) y->left->parent = x;
        y->parent = x->parent;
        if (!x->parent) root = y;
        else if (x->parent->left == x) x->parent->left = y; 
        else x->parent->right = y;
        y->left = x;
        x->parent = y;

        upd(x);
        upd(y);
        return y;
    }
   AvlNode* rightRotation(AvlNode* x) {
       AvlNode* y = x->left;
        x->left = y->right; 
        if (y->right) y->right->parent = x;
        y->parent = x->parent;
        if (!x->parent) root = y; 
        else if (x->parent->left == x) x->parent->left = y; 
        else x->parent->right = y;
        y->right = x; 
        x->parent = y;
        upd(x); 
        upd(y);
        return y;
    }

    void rebalanceUp(AvlNode* n) {
        while (n) {
            upd(n);
            int bf = getHeight(n->left) - getHeight(n->right);
            if (bf > 1) {
                if (getHeight(n->left->left) < getHeight(n->left->right)) leftRotation(n->left);   
                n = rightRotation(n);
            } else if (bf < -1) {
                if (getHeight(n->right->right) < getHeight(n->right->left)) rightRotation(n->right);   
                n = leftRotation(n);
            }
            n = n->parent;
        }
    }
   
    AvlNode* insertAfter(AvlNode* anchor, unsigned long long id, const string& text, const string& author) {
        AvlNode* x = new AvlNode(id, text, author);
        tracker::made++;

        if (!root) {
            root = x;
        }
        else if (!anchor) {
            AvlNode* temp = root;
            while (temp->left != nullptr) temp = temp->left;
            temp->left = x;
            x->parent = temp;
        }
        else if (anchor->right == nullptr) {
            anchor->right = x;
            x->parent = anchor;
        }
        else {
            AvlNode* temp = anchor->right;
            while (temp->left != nullptr) temp = temp->left;
            temp->left = x;
            x->parent = temp;
        }

        ids.put(id, x);
        rebalanceUp(x->parent);
        return x;
    }
    void erase(AvlNode* n) {                  
        ids.erase(n->id);
        if (n->left && n->right) {                  
           AvlNode* s = n->right;
           while (s->left) s = s->left;
            n->id = s->id;
            n->text = s->text;
            n->author = s->author;
            ids.put(n->id, n);
            n = s;
        }
       AvlNode* child = n->left ? n->left : n->right;
       AvlNode* par = n->parent;
        if (child!=nullptr) child->parent = par;
        if (!par) root = child; else if (par->left == n)
            par->left = child;
        else par->right = child;
        deallocate(n);
        rebalanceUp(par);
    }
   AvlNode* select(int k) const {            
       AvlNode* n = root;
        while (n!=nullptr) {
            int ls = getSize(n->left);
            if (k <= ls) n = n->left;
            else if (k == ls + 1) return n;
            else { k -= ls + 1; n = n->right; }
        }
        return 0;
    }
    int rank(AvlNode* n) const {              
        int r = getSize(n->left) + 1;
        while (n->parent) 
        { if (n->parent->right == n)
            r += getSize(n->parent->left) + 1; 
        n = n->parent; 
        }
        return r;
    }
   AvlNode* first() const
   {
       AvlNode* n = root; 
   while (n && n->left) n = n->left;
   return n; 
   }

   AvlNode* last() const
   {
       AvlNode* temp = root; 
   while (temp && temp->right) 
       temp = temp->right; 
   return temp;
   }
    static  AvlNode* next(AvlNode* n) {
        if (n->right) { n = n->right; while (n->left) n = n->left; return n; }
        while (n->parent && n->parent->right == n)
            n = n->parent;
        return n->parent;
    }

    void clear() 
    { freeRec(root);
    root = nullptr; 
    ids.clear(); 
    }

    static AvlNode* clone(AvlNode* n,AvlNode* par) {
        if (n==nullptr) return 0;
       AvlNode* child = new AvlNode(n->id,n->text,n->author);
       tracker::made++;
        child->parent = par;
        child->left = clone(n->left, child);
        child->right = clone(n->right, child);
        child->height = n->height;
        child->size = n->size;
        return child;
    }
    void copyFrom(const LineTree& o) {    
        clear();
        root = clone(o.root, 0);
        for (AvlNode* x = first(); x; x = next(x)) ids.put(x->id, x);
    }
    void swapWith(LineTree& o) {
       AvlNode* temp = root; 
       root = o.root;
       o.root = temp;
        ids.swapWith(o.ids);
    }
  
    bool verify(string& why) const {
        if (root && root->parent) { why = "avl-parent|root has a parent"; return false; }
        int count = 0;
        if (!chk(root, why, count)) return false;
        if (count != ids.count) { why = "lineid-map|map holds " + to_string(ids.count) + " entries, tree " + to_string(count) + " lines"; return false; }
        return true;
    }
    bool chk(AvlNode* n, string& why, int& cnt) const {
        if (!n) return true;
        cnt++;
        string nm = "node L" + to_string(n->id);
        if (n->left!=nullptr && n->left->parent != n)
        { why = "avl-parent|" + nm + ", left child has wrong parent";
        return false;
        }
        if (n->right!=nullptr && n->right->parent != n) 
        { why = "avl-parent|" + nm + ", right child has wrong parent";
        return false;
        }
        if (!chk(n->left, why, cnt) || !chk(n->right, why, cnt)) return false;
        int bf = getHeight(n->left) - getHeight(n->right);
        if (bf > 1 || bf < -1) { why = "avl-balance|" + nm + ", balance factor " + to_string(bf); return false; }
        if (n->height != 1 + getMax(getHeight(n->left), getHeight(n->right))) { why = "avl-height|" + nm + ", wrong height"; return false; }
        if (n->size != 1 + getSize(n->left) + getSize(n->right)) { why = "avl-size|" + nm + ", wrong subtree size"; return false; }
       AvlNode** m = ids.find(n->id);
        if (!m || *m != n) { why = "lineid-map|" + nm + " is not mapped to its node"; return false; }
        return true;
    }
};
