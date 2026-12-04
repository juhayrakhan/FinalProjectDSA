
/// COMPLETE
#include "engine/engine.h"
using namespace std;

void runEngine() {
	Engine e;
	FileInput si("tests.txt");
	e.run(si);
}

int main(int argc, char** argv) {
	track_made = 0; track_freed = 0;
	runEngine();
	unsigned long long live = track_made - track_freed;

	cout << "allocations: " << track_made << " made, " << track_freed << " freed, " << live << " live\n";
	if (live) cout << "LEAK: " << live << " live allocations\n";
}

/// Done:
/// main.cpp
/// tracker.h
///