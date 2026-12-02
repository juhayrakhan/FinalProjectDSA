#pragma once

/// COMPLETE
#include <iostream>
using namespace std;

struct tracker { static unsigned long long made, freed; };
unsigned long long tracker::made = 0;
unsigned long long tracker::freed = 0;

template <class X>
static X* allocate(int size = 1) {
    if (size < 0) { cout << "ILLEGAL ALLOCATION"; return nullptr; }
    tracker::made++;
    if (size == 1) return new X;
    return new X[size];
}

template <class X>
static void deallocate(X* val, int size = 1) {
    if (size < 0) { cout << "ILLEGAL DeALLOCATION"; return; }
    if (!val) return;
    tracker::freed++;
    if (size == 1) delete val;
    else delete[] val;
}