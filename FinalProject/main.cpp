
/// COMPLETE
#include "engine/engine.h"
using namespace std;

void runEngine() {
	Engine e;
	FileInput si("tests.txt");
	e.run(si);
}

int main(int argc, char** argv) {
	track::made = 0; track::freed = 0;
	runEngine();
	unsigned long long live = track::made - track::freed;

	cout << "allocations: " << track::made << " made, " << track::freed << " freed, " << live << " live\n";
	if (live) cout << "LEAK: " << live << " live allocations\n";

	cout << "\n\n"; track::made = 0; track::freed = 0;
	Fuzz("42.txt");
}

/// Done:
/// main.cpp
/// tracker.h
///