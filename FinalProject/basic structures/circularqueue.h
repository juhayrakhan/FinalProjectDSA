#pragma once

/// complete 

template <class X>
struct CircularQueue {
	X* arr;
	int cap;
	int head;
	int count;
	CircularQueue() : arr(nullptr), cap(0), head(0), count(0) {}
	~CircularQueue()
	{
		deallocate<>(arr,2);
	}
	int size() const
	{
		return count;
	}
	void push(const X& v) {
		if (count == cap) {
			X tmp = v;
			int nc = cap ? cap * 2 : 4;
			X* b = allocate<X>(nc);
			for (int i = 0; i < count; i++) b[i] = arr[(head + i) % cap];
			deallocate<>(arr,2);
			arr = b;
			cap = nc;
			head = 0;
			arr[count++] = tmp;
		}
		else
		{
			arr[(head + count) % cap] = v;
			count++;
		}
	}
	X pop()
	{
		X r = arr[head];
		head = (head + 1) % cap;
		count--;
		return r;
	}
	X& get(int i)
	{
		return arr[(head + i) % cap];
	}
	void clear()
	{
		head = 0;
		count = 0;
	}
	void takeFrom(CircularQueue& o) {
		deallocate<>(arr,2);
		arr = o.arr;
		cap = o.cap;
		head = o.head;
		count = o.count;
		o.arr = 0;
		o.cap = 0;
		o.head = 0;
		o.count = 0;
	}
};