#pragma once

/// COMPLETE
#include <iostream>
using namespace std;

struct track {
    inline static unsigned long long made=0;
    inline static unsigned long long freed=0;
};

template <class X>
inline static X* allocate(int size = 1) {
    if (size < 0) { cout << "ILLEGAL ALLOCATION"; return nullptr; }
    track::made++;
    if (size == 1) return new X;
    return new X[size];
}

template <class X>
inline static void deallocate(X* val, int size = 1) {
    if (!val) return;
    // no error message above bcs early dynamic array runs do dealloc nullptrs
    // some other places also do that
    if (size <= 0) { cout << "ILLEGAL DeALLOCATION"; return; }
    track::freed++;
    if (size == 1) delete val;
    else delete[] val;
}

// for objects that need parametrised constructors, above doesn't work
// so we just did track::made++ wherever it ended up happening in code
// dealloc still wrks for those tho
//
