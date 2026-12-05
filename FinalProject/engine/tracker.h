#pragma once

/// COMPLETE
#include <iostream>
using namespace std;

unsigned long long track_made = 0;
unsigned long long track_freed = 0;

template <class X>
static X* allocate(int size = 1) {
    if (size < 0) { cout << "ILLEGAL ALLOCATION"; return nullptr; }
    track_made++;
    if (size == 1) return new X;
    return new X[size];
}

template <class X>
static void deallocate(X* val, int size = 1) {
    if (!val) return;
    // no error message above bcs early dynamic array runs do dealloc nullptrs
    // some other places also do that
    if (size <= 0) { cout << "ILLEGAL DeALLOCATION"; return; }
    track_freed++;
    if (size == 1) delete val;
    else delete[] val;
}

// for objects that need parametrised constructors, above doesn't work
// so we just did track_made++ wherever it ended up happening in code
// dealloc still wrks for those tho
//
