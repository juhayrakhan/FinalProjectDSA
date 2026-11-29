#pragma once
#include "../basic structures/dynamicarray.h"
#include <string>
using namespace std;

// ---------------------------------------------------------------- Text helpers
// token: maximal run of English letters/digits, lowercased (Section 2)
void tokenize(const string& s, DynamicArray<string>& out);
bool hasTok(DynamicArray<string>& a, const string& x);
void distinctTok(const string& s, DynamicArray<string>& out);
// percentage rounded to a whole number, halves up
int pctRound(long num, long den);
bool parseInt(const string& s, int& out);