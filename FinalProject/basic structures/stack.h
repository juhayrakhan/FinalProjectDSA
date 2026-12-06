#pragma once
#include "dynamicarray.h"

/// complete 

template <class X>
struct Stack {
	DynamicArray<X> arr;
	void push(const X& v) { arr.push(v); }
	X pop() { return arr.pop(); }
	bool empty() const { return arr.empty(); }
	int size() const { return arr.size(); }
};

