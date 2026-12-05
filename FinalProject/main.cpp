
/// COMPLETE
#include "engine/engine.h"
using namespace std;

void runEngine() {
	Engine e;
	// TerminalInput x;
	// e.run(x);
	FileInput si("tests.txt");
	e.run(si);
}

int main(int argc, char** argv) {
	track::made = 0; track::freed = 0;
	runEngine();
	unsigned long long live = track::made - track::freed;

	cout << "\n\nallocations: " << track::made << " made, " << track::freed << " freed, " << live << " live\n";
	if (live) cout << "LEAK: " << live << " live allocations\n";

	cout << "\n\n"; track::made = 0; track::freed = 0;
}

/// all else complete shukar
/// all ai comments gone
/// "cmd" gone
/// 
/// 34 funcs left to humanise
///
/// • (2) Explorer.cpp:  (Ls, Restore)
/// • (9) Doc.cpp : (As, doInsert, Embed, showDoc, Show, Authors, Tac, Save, Discard)
/// • (4) History.cpp : (Fork, Common, resolveConflict, Merge)
/// • (14) Search.cpp : (freeShingleList, buildDocShingles, pairCounts, wouldCycle, addRef, applyGraphOps, healAll, Search, Related, Similar, pairCounts, blockedWordOk, isBlockedTok, Fptest)
/// • (5) Tools.cpp : (finishcheck, Check, fail, runCheck, checkInner)
/// 
/// 
/// apart from that:
///		bloom.h, hash.h and mergesort.h MAYBEEEE need humanising aswell
/// 