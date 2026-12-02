
/// COMPLETE
#include "core/engine.h"
using namespace std;

void runEngine() {
	Engine e;
	TerminalInput si;
	e.run(si);
}

int main(int argc, char** argv) {
	tracker::made = 0; tracker::freed = 0;
	runEngine();
	unsigned long long live = tracker::made - tracker::freed;

	cout << "allocations: " << tracker::made << " made, " << tracker::freed << " freed, " << live << " live\n";
	if (live) cout << "LEAK: " << live << " live allocations\n";
}