#pragma once
#include "dynamicarray.h"
#include<iostream>
#include<string>
using namespace std;
//done need approval from juhara
//removed this got same output but incase it was this line
////static_assert(BP_ORDER >= 3, "B+ tree order must be at least 3");
const int BP_ORDER = 4;

const int BP_FUZZ_ORDER = 3;

struct Posting
{
    unsigned int file;
    unsigned long long line;
    Posting(): file(-1), line(-1){}
};

inline int cmpPost(const Posting& a, const Posting& b) {
    if (a.file != b.file) return a.file < b.file ? -1 : 1;
    if (a.line != b.line) return a.line < b.line ? -1 : 1;
    return 0;
}
struct KP
{
    string key;
    Posting p;
    KP(): key(""){}
};

struct BNode {
    bool leaf;
    int nk;
    string* keys;
    BNode** ch;
    DynamicArray<Posting>** post;
    BNode* next;

};

struct BPlus {
    int m; BNode* root;
    struct Split
    {
        bool did;
        string key;
        BNode* right;
    };

    BPlus(int order) : m(order), root(nullptr) {}
    ~BPlus()
    {
        freeRec(root);
    }

    int minLeaf() const
    {
        return m / 2;
    }
    int minCh() const
    {
        return (m + 1) / 2;
    }

    BNode* mk(bool leaf) {
        BNode* n = allocate<BNode>();
        n->leaf = leaf;
        n->nk = 0;
        n->next = 0;
        n->ch = 0;
        n->post = 0;
        n->keys = allocate < string>(m + 2);
        if (leaf)
        {
            n->post = allocate< DynamicArray<Posting>*>(m + 2);
            for (int i = 0; i < m + 2; i++)
                n->post[i] = 0;
        }
        else
        {
            n->ch = allocate < BNode *>(m + 3);
            for (int i = 0; i < m + 3; i++)
                n->ch[i] = 0;
        }
        return n;
    }
    void freeNode(BNode* n)
    {
        deallocate<>(n->keys,2);
        deallocate<>(n->ch,2);
        deallocate<>(n->post,2);
        deallocate<>(n);
    }
    void freeRec(BNode* n) {
        if (n == nullptr) return;
        if (n->leaf)
        {
            for (int i = 0; i < n->nk; i++)
                deallocate<>(n->post[i]);
        }
        else
        {
            for (int i = 0; i <= n->nk; i++)
                freeRec(n->ch[i]);
        }
        freeNode(n);
    }


    BNode* leafFor(const string& key) const {
        BNode* n = root;
        while (n != nullptr && !n->leaf) {
            int i = 0;
            while (i < n->nk && !(key < n->keys[i])) i++;
            n = n->ch[i];
        }
        return n;
    }
    DynamicArray<Posting>* get(const string& key) const {
        BNode* l = leafFor(key);
        if (l == nullptr) return 0;
        for (int i = 0; i < l->nk; i++)
            if (l->keys[i] == key)
                return l->post[i];
        return 0;
    }
    BNode* firstLeaf() const
    {
        BNode* n = root;
        while (n != nullptr && !n->leaf)
            n = n->ch[0];
        return n;
    }


    void insert(const string& key, const Posting& p) {
        if (!root) root = mk(true);
        Split s = ins(root, key, p);
        if (s.did) {
            BNode* r = mk(false);
            r->ch[0] = root;
            r->ch[1] = s.right;
            r->keys[0] = s.key;
            r->nk = 1;
            root = r;
        }
    }
    Split ins(BNode* n, const string& key, const Posting& p) {
        Split res;
        res.did = false;
        res.right = 0;
        if (n->leaf) {
            int i = 0;
            while (i < n->nk && n->keys[i] < key) i++;
            if (i < n->nk && n->keys[i] == key) {
                DynamicArray<Posting>& L = *n->post[i];
                int j = 0;
                while (j < L.size() && cmpPost(L[j], p) < 0) j++;
                if (j < L.size() && cmpPost(L[j], p) == 0) return res;
                L.insertAt(j, p);
                return res;
            }
            for (int j = n->nk; j > i; j--)
            {
                n->keys[j] = n->keys[j - 1];
                n->post[j] = n->post[j - 1];
            }
            n->keys[i] = key;
            n->post[i] = allocate < DynamicArray<Posting>>();
            n->post[i]->push(p);
            n->nk++;
            if (n->nk >= m) {
                int left = n->nk / 2;
                BNode* r = mk(true);
                for (int j = left; j < n->nk; j++)
                {
                    r->keys[j - left] = n->keys[j];
                    r->post[j - left] = n->post[j];
                    n->post[j] = 0;
                }
                r->nk = n->nk - left;
                n->nk = left;
                r->next = n->next;
                n->next = r;
                res.did = true;
                res.key = r->keys[0];
                res.right = r;
            }
            return res;
        }
        int i = 0;
        while (i < n->nk && !(key < n->keys[i])) i++;
        Split cs = ins(n->ch[i], key, p);
        if (cs.did) {
            for (int j = n->nk; j > i; j--) n->keys[j] = n->keys[j - 1];
            for (int j = n->nk + 1; j > i + 1; j--) n->ch[j] = n->ch[j - 1];
            n->keys[i] = cs.key;
            n->ch[i + 1] = cs.right;
            n->nk++;
            if (n->nk >= m) {
                int mid = n->nk / 2;
                BNode* r = mk(false);
                r->nk = n->nk - mid - 1;
                for (int j = 0; j < r->nk; j++) r->keys[j] = n->keys[mid + 1 + j];
                for (int j = 0; j <= r->nk; j++) r->ch[j] = n->ch[mid + 1 + j];
                res.did = true;
                res.key = n->keys[mid];
                res.right = r;
                n->nk = mid;
            }
        }
        return res;
    }


    void remove(const string& key, const Posting& p) {
        if (!root) return;
        rem(root, key, p);
        if (root->leaf && root->nk == 0) { freeNode(root); root = 0; }
        else if (!root->leaf && root->nk == 0) { BNode* c = root->ch[0]; freeNode(root); root = c; }
    }
    void rem(BNode* n, const string& key, const Posting& p) {
        if (n->leaf) {
            int i = 0;
            while (i < n->nk && n->keys[i] < key) i++;
            if (i >= n->nk || !(n->keys[i] == key)) return;
            DynamicArray<Posting>& L = *n->post[i];
            int j = 0;
            while (j < L.size() && cmpPost(L[j], p) != 0) j++;
            if (j >= L.size()) return;
            L.removeAt(j);
            if (L.empty()) {
                deallocate<>(n->post[i]);
                for (int q = i + 1; q < n->nk; q++)
                {
                    n->keys[q - 1] = n->keys[q];
                    n->post[q - 1] = n->post[q];
                }
                n->nk--;
            }
            return;
        }
        int i = 0;
        while (i < n->nk && !(key < n->keys[i])) i++;
        rem(n->ch[i], key, p);
        fix(n, i);
    }
    void dropKeyChild(BNode* n, int ki, int ci) {
        for (int j = ki + 1; j < n->nk; j++)
            n->keys[j - 1] = n->keys[j];
        for (int j = ci + 1; j <= n->nk; j++)
            n->ch[j - 1] = n->ch[j];
        n->nk--;
    }

    void fix(BNode* n, int i) {
        BNode* c = n->ch[i];
        BNode* left;
        if (i > 0) left = n->ch[i - 1];
        else left = nullptr;
        BNode* right;
        if (i < n->nk) right = n->ch[i + 1];
        else right = nullptr;

        if (c->leaf == true) {
            if (c->nk >= minLeaf()) return;
            if (left != nullptr && left->nk > minLeaf())
            {
                for (int j = c->nk; j > 0; j--)
                {
                    c->keys[j] = c->keys[j - 1];
                    c->post[j] = c->post[j - 1];
                }
                c->keys[0] = left->keys[left->nk - 1];
                c->post[0] = left->post[left->nk - 1];
                left->post[left->nk - 1] = 0;
                left->nk--;
                c->nk++;
                n->keys[i - 1] = c->keys[0];
            }
            else if (right != nullptr && right->nk > minLeaf())
            {
                c->keys[c->nk] = right->keys[0];
                c->post[c->nk] = right->post[0];
                c->nk++;
                for (int j = 1; j < right->nk; j++)
                {
                    right->keys[j - 1] = right->keys[j];
                    right->post[j - 1] = right->post[j];
                }
                right->post[right->nk - 1] = 0;
                right->nk--;
                n->keys[i] = right->keys[0];
            }
            else if (left != nullptr) {
                for (int j = 0; j < c->nk; j++)
                {
                    left->keys[left->nk + j] = c->keys[j];
                    left->post[left->nk + j] = c->post[j];
                    c->post[j] = 0;
                }
                left->nk += c->nk;
                left->next = c->next;
                freeNode(c);
                dropKeyChild(n, i - 1, i);
            }
            else if (right != nullptr) {
                for (int j = 0; j < right->nk; j++)
                {
                    c->keys[c->nk + j] = right->keys[j];
                    c->post[c->nk + j] = right->post[j];
                    right->post[j] = 0;
                }
                c->nk += right->nk;
                c->next = right->next;
                freeNode(right);
                dropKeyChild(n, i, i + 1);
            }
            return;
        }
        if (c->nk + 1 >= minCh()) return;
        if (left != nullptr && left->nk + 1 > minCh())
        {
            for (int j = c->nk; j > 0; j--)
                c->keys[j] = c->keys[j - 1];
            for (int j = c->nk + 1; j > 0; j--)
                c->ch[j] = c->ch[j - 1];
            c->keys[0] = n->keys[i - 1];
            c->ch[0] = left->ch[left->nk];
            n->keys[i - 1] = left->keys[left->nk - 1];
            left->nk--;
            c->nk++;
        }
        else if (right != nullptr && right->nk + 1 > minCh()) {
            c->keys[c->nk] = n->keys[i];
            c->ch[c->nk + 1] = right->ch[0];
            c->nk++;
            n->keys[i] = right->keys[0];
            for (int j = 1; j < right->nk; j++)
                right->keys[j - 1] = right->keys[j];
            for (int j = 1; j <= right->nk; j++)
                right->ch[j - 1] = right->ch[j];
            right->nk--;
        }
        else if (left != nullptr)
        {
            left->keys[left->nk] = n->keys[i - 1];
            for (int j = 0; j < c->nk; j++)
                left->keys[left->nk + 1 + j] = c->keys[j];
            for (int j = 0; j <= c->nk; j++)
                left->ch[left->nk + 1 + j] = c->ch[j];
            left->nk += 1 + c->nk;
            freeNode(c);
            dropKeyChild(n, i - 1, i);
        }
        else if (right != nullptr) {
            c->keys[c->nk] = n->keys[i];
            for (int j = 0; j < right->nk; j++)
                c->keys[c->nk + 1 + j] = right->keys[j];
            for (int j = 0; j <= right->nk; j++)
                c->ch[c->nk + 1 + j] = right->ch[j];
            c->nk += 1 + right->nk;
            freeNode(right);
            dropKeyChild(n, i, i + 1);
        }
    }


    static bool startsWith(const string& k, const string& pre) {
        if (k.size() < pre.size()) return false;
        for (int i = 0; i < pre.size(); i++) if (k[i] != pre[i]) return false;
        return true;
    }

    void scanPrefix(const string& pre, DynamicArray<Posting>& out) const {
        BNode* leaf = leafFor(pre);
        int pos = 0;
        if (leaf) while (pos < leaf->nk && leaf->keys[pos] < pre) pos++;
        while (leaf) {
            for (int i = pos; i < leaf->nk; i++) {
                if (!startsWith(leaf->keys[i], pre)) return;
                for (int j = 0; j < leaf->post[i]->size(); j++) out.push((*leaf->post[i])[j]);
            }
            leaf = leaf->next; pos = 0;
        }
    }
    void collectFile(unsigned int file, DynamicArray<KP>& out) const {
        for (BNode* leaf = firstLeaf(); leaf; leaf = leaf->next)
            for (int i = 0; i < leaf->nk; i++)
                for (int j = 0; j < leaf->post[i]->size(); j++)
                    if ((*leaf->post[i])[j].file == file)
                    {
                        KP kp; kp.key = leaf->keys[i];
                        kp.p = (*leaf->post[i])[j];
                        out.push(kp);
                    }
    }
    void purgeFile(unsigned int file) {
        DynamicArray<KP> v; collectFile(file, v);
        for (int i = 0; i < v.size(); i++)
            remove(v[i].key, v[i].p);
    }
    void copyFile(unsigned int from, unsigned int to) {
        DynamicArray<KP> v; collectFile(from, v);
        for (int i = 0; i < v.size(); i++)
        {
            Posting p = v[i].p;
            p.file = to;
            insert(v[i].key, p);
        }
    }


    bool verify(string& str) const {
        if (!root) return true;
        DynamicArray<BNode*> leaves; int depth = -1;
        if (!vrec(root, 0, depth, 0, 0, leaves, str)) return false;
        for (int i = 0; i + 1 < leaves.size(); i++)
            if (leaves[i]->next != leaves[i + 1])
            {
                str = "leaf link does not point to the next leaf";
                return false;
            }
        if (leaves.size() && leaves[leaves.size() - 1]->next)
        {
            str = "last leaf has a next link";
            return false;
        }
        return true;
    }
    bool vrec(BNode* n, int d, int& depth, const string* lo, const string* hi, DynamicArray<BNode*>& leaves, string& str) const {
        bool isRoot;
        if (n == root) isRoot = true;
        else isRoot = false;
        for (int i = 0; i < n->nk; i++) {
            if (i && !(n->keys[i - 1] < n->keys[i]))
            {
                str = "keys out of order in a node";
                return false;
            }
            if (lo && n->keys[i] < *lo)
            {
                str = "key '" + n->keys[i] + "' below its subtree range";
                return false;
            }
            if (hi && !(n->keys[i] < *hi))
            {
                str = "key '" + n->keys[i] + "' above its subtree range";
                return false;
            }
        }
        if (n->leaf) {
            if (n->nk > m - 1)
            {
                str = "leaf overfull";
                return false;
            }
            if (!isRoot && n->nk < minLeaf()) {
                str = "leaf underfull";
                return false;
            }
            for (int i = 0; i < n->nk; i++) {
                DynamicArray<Posting>& L = *n->post[i];
                if (L.empty())
                {
                    str = "empty posting list for '" + n->keys[i] + "'";
                    return false;
                }
                for (int j = 1; j < L.size(); j++)
                    if (cmpPost(L[j - 1], L[j]) >= 0)
                    {
                        str = "postings of '" + n->keys[i] + "' not sorted";
                        return false;
                    }
            }
            if (depth < 0) depth = d;
            else if (depth != d)
            {
                str = "leaves at different depths";
                return false;
            }
            leaves.push(n);
            return true;
        }
        if (n->nk + 1 > m)
        {
            str = "internal node overfull";
            return false;
        }
        if (!isRoot && n->nk + 1 < minCh())
        {
            str = "internal node underfull";
            return false;
        }
        if (isRoot && n->nk < 1)
        {
            str = "internal root with a single child";
            return false;
        }
        for (int i = 0; i <= n->nk; i++) {
            const string* l2;
            if (i > 0) l2 = &n->keys[i - 1];
            else l2 = lo;
            const string* h2;
            if (i < n->nk) h2 = &n->keys[i];
            else
                h2 = hi;
            if (!vrec(n->ch[i], d + 1, depth, l2, h2, leaves, str))
                return false;
        }
        return true;
    }
};