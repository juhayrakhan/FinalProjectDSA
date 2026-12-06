#include "minheap.h"

/// complete 

template <class X>
void swapItems(X& a, X& b) {
    X temp = a;
    a = b;
    b = temp;
}

template <class X, class C>
void siftDown(X* arr, int start, int end, C lf) {
    int root = start;
    while (2 * root + 1 < end) {
        int child = 2 * root + 1;
        int swapIdx = root;
        if (lf(arr[swapIdx], arr[child]))
            swapIdx = child;
        if (child + 1 < end && lf(arr[swapIdx], arr[child + 1]))
            swapIdx = child + 1;
        if (swapIdx == root)
            return;
        swapItems(arr[root], arr[swapIdx]);
        root = swapIdx;
    }
}

template <class X, class C>
void stableSort(DynamicArray<X>& v, C lf) {
    int n = v.size();
    if (n < 2) return;

    for (int start = (n - 2) / 2; start >= 0; start--)
        siftDown(v.arr, start, n, lf);

    for (int end = n - 1; end > 0; end--) {
        swapItems(v.arr[0], v.arr[end]);
        siftDown(v.arr, 0, end, lf);
    }
}