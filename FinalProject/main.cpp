// main.cpp - PaperTrail entry point.
//   ./papertrail            interactive console
//   ./papertrail script.txt run a script, then behave as if `exit` was typed
// Build: g++ -std=c++17 -Wall -Wextra -o papertrail main.cpp
#include "tracker.h"      // must come first: replaces global operator new/delete
#include "core/engine.h"
using namespace std;

int main(int argc, char** argv) {
    trk::made = 0; trk::freed = 0;
    int rc = 0;
    {
        Engine e(BP_ORDER, false);             // compile-time B+ tree order (fuzz runs use BP_FUZZ_ORDER = 3)
        if (argc > 1) {
            FileInput f(argv[1]);
            if (!f.ok) { cout << "error: cannot open " << argv[1] << "\n"; rc = 1; }
            else { e.run(f); if (e.isOn()) e.finishCheck(); }
        } else {
            TerminalInput si;
            e.run(si);
        }
        if (e.isHalted()) rc = 2;
    }                                           // everything is freed here
    unsigned long live = trk::made - trk::freed;
    cout << "allocations: " << trk::made << " made, " << trk::freed << " freed, " << live << " live\n";
    if (live != 0) { cout << "LEAK: " << live << " live allocations\n"; return 1; }
    return rc;

    // all public funcs
    Engine e2(BP_ORDER,false);
    e2.currentDoc();
    //e2.execute();
    e2.finishCheck();
    e2.getCheckCount();
    e2.isHalted();
    e2.isOn();
    //e2.run();
    e2.~Engine();

}


/// Changes to be done
/// 1. remove tracker.h implementation
/// 2. repurpose engine.h to include tracker.h
/// 3. jese direcxtx3d11 ka by reference return hey, use that to track allocation
/// 4. non ai these files:
///     bloom, avl, bplus, all of engine
/// 5. remove args from main