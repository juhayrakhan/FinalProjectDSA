#include "../engine/engine.h"
using namespace std;

void runEngine() {
	Engine e;
	// TerminalInput x;
	// e.run(x);
	FileInput si("tests/tests.txt");
	e.run(si);
}


int main(int argc, char** argv) {
	track::made = 0; track::freed = 0;
	runEngine();
	unsigned long long live = track::made - track::freed;

	cout << "\n\nallocations: " << track::made << " made, " << track::freed << " freed, " << live << " live\n";
	if (live) cout << "LEAK: " << live << " live allocations\n";

	cout << "\n\n"; track::made = 0; track::freed = 0;

	return 0;
}