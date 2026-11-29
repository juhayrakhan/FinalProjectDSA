#pragma once
#include "../basic structures/dynamicarray.h"
#include <string>
using namespace std;

// ---------------------------------------------------------------- Text helpers
// token: maximal run of English letters/digits, lowercased (Section 2)
void tokenize(const std::string& s, DynamicArray<std::string>& out);
bool hasTok(DynamicArray<std::string>& a, const std::string& x);
void distinctTok(const std::string& s, DynamicArray<std::string>& out);
// percentage rounded to a whole number, halves up
int pctRound(long num, long den);
bool parseInt(const std::string& s, int& out);