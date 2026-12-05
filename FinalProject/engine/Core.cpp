#include "engine.h"

/// only these funcs allowed for shahji to run

void Engine::execute(const string& line) {
	tick++;                                   // now(): one tick per command line
	bool wasOn = checkOn;
	DynamicArray<string> t; string tail;
	split(line, t, tail);
	bool isCheck = false;
	if (t.size() == 0) {
		if (!tail.empty()) LF.printerr("unknown command \"" + tail + "\"");
	}
	else {
		const string& c = t[0];
		int na = t.size() - 1 + (tail.empty() ? 0 : 1);
		if (c == "check") isCheck = true;
		if (c == "exit") isCheck = true;
		if (c == "pwd") { if (na) LF.usage("pwd"); else LF.print_wline(cwd->path); }
		else if (c == "cd") { if (na != 1 || !tail.empty()) LF.usage("cd <path>"); else Cd(t[1]); }
		else if (c == "ls") { if (!tail.empty()) LF.usage("ls [name|modified|size|ext] [asc|desc]"); else Ls(t); }
		else if (c == "mkdir") { if (na != 1 || !tail.empty()) LF.usage("mkdir <name>"); else Mkdir(t[1]); }
		else if (c == "new") { if (na != 1 || !tail.empty()) LF.usage("new <name>"); else New(t[1]); }
		else if (c == "open") { if (na != 1 || !tail.empty()) LF.usage("open <name>"); else Open(t[1]); }
		else if (c == "star") { if (na != 1 || !tail.empty()) LF.usage("star <name>"); else Star(t[1], true); }
		else if (c == "unstar") { if (na != 1 || !tail.empty()) LF.usage("unstar <name>"); else Star(t[1], false); }
		else if (c == "props") { if (na != 1 || !tail.empty()) LF.usage("props <name>"); else Props(t[1]); }
		else if (c == "rm") { if (na != 1 || !tail.empty()) LF.usage("rm <name>"); else Rm(t[1]); }
		else if (c == "bin") { if (na) LF.usage("bin"); else Bin(); }
		else if (c == "restore") { if (na != 1 || !tail.empty()) LF.usage("restore <n>"); else Restore(t[1]); }
		else if (c == "emptybin") { if (na) LF.usage("emptybin"); else EmptyBin(); }
		else if (c == "as") As(t, tail);
		else if (c == "show") { if (na) LF.usage("show"); else Show(); }
		else if (c == "authors") { if (na) LF.usage("authors"); else Authors(); }
		else if (c == "save") { if (na) LF.usage("save"); else Save(); }
		else if (c == "discard") { if (na) LF.usage("discard"); else Discard(); }
		else if (c == "tac") { if (na != 1 || !tail.empty()) LF.usage("tac <name>"); else Tac(t[1]); }
		else if (c == "log") { if (na) LF.usage("log"); else Log(); }
		else if (c == "view") { if (na != 1 || !tail.empty()) LF.usage("view <commit>"); else View(t[1]); }
		else if (c == "fork") { if (na != 2 || !tail.empty()) LF.usage("fork <doc> <new-name>"); else Fork(t[1], t[2]); }
		else if (c == "common") { if (na != 2 || !tail.empty()) LF.usage("common <doc1> <doc2>"); else Common(t[1], t[2]); }
		else if (c == "merge") {
			if (na != 3 || !tail.empty() || t[2] != "into") LF.usage("merge <incoming> into <current>");
			else Merge(t[1], t[3]);
		}
		else if (c == "search") { if (na != 1 || !tail.empty()) LF.usage("search <word> or search <prefix>*"); else Search(t[1]); }
		else if (c == "backlinks") { if (na) LF.usage("backlinks"); else Backlinks(); }
		else if (c == "related") { if (na != 1 || !tail.empty()) LF.usage("related <h>"); else Related(t[1]); }
		else if (c == "broken") { if (na) LF.usage("broken"); else Broken(); }
		else if (c == "orphans") { if (na) LF.usage("orphans"); else Orphans(); }
		else if (c == "similar") { if (na < 1 || na > 2 || !tail.empty()) LF.usage("similar <k> [percent]"); else Similar(t); }
		else if (c == "block") { if (na != 1 || !tail.empty()) LF.usage("block <word>"); else Block(t[1]); }
		else if (c == "unblock") { if (na != 1 || !tail.empty()) LF.usage("unblock <word>"); else Unblock(t[1]); }
		else if (c == "blocked") { if (na) LF.usage("blocked"); else Blocked(); }
		else if (c == "fptest") { if (na != 4 || !tail.empty()) LF.usage("fptest <bloom|counting> <m> <k> <n>"); else Fptest(t[1], t[2], t[3], t[4]); }
		else if (c == "check") { if (na != 1 || !tail.empty()) LF.usage("check on|off"); else Check(t[1]); }
		else if (c == "fuzz") { if (na != 2 || !tail.empty()) LF.usage("fuzz <seed> <count>"); else Fuzz(t[1], t[2]); }
		else if (c == "run") { if (na != 1 || !tail.empty()) LF.usage("run <file>"); else Run(t[1]); }
		else if (c == "exit") { if (na) LF.usage("exit"); else { if (checkOn) finishCheck(); exiting = true; } }
		else LF.printerr("unknown command \"" + c + "\"");
	}
	if (wasOn && checkOn && !isCheck && !halted) { checkCount++; runCheck(); }
}

void Engine::run(Input& src) {
	Input* saveIn = input; bool saveScript = script;
	input = &src; script = src.isScript();
	string line;
	while (!exiting && !halted) {
		if (!script) { LF.printt(crumb() + " $ "); if (!quiet) cout.flush(); }
		if (!src.line(line)) { if (!script) LF.print_wline(""); exiting = script ? exiting : true; break; }
		int s = 0;
		while (s < line.size() && (line[s] == ' ' || line[s] == '\t')) s++;
		if (s >= line.size() || line[s] == '#') continue;
		if (script) LF.print_wline(crumb() + " $ " + line);
		execute(line);
	}
	input = saveIn; script = saveScript;
}

void Engine::finishCheck() {
	LF.print_wline("invariants: all ok (checked after " + LF.stringifynum(checkCount) + " commands)");
	checkOn = false; checkCount = 0;
}

/// not these

string Engine::crumb() {
	DynamicArray<string> rev;
	for (FileNode* n = cwd; n != root; n = n->parent) rev.push(n->name);
	DynamicArray<string> seg;
	seg.push("root");
	for (int i = rev.size() - 1; i >= 0; i--) seg.push(rev[i]);
	if (cur) seg.push(cur->node->name);
	string full;
	for (int i = 0; i < seg.size(); i++) { if (i) full += " > "; full += seg[i]; }
	if (full.size() <= 40) return full;
	// "root > ... > " is 13 characters; keep as many trailing segments as still fit input 40
	int best = 1;
	for (int k = 1; k < seg.size(); k++) {
		int L = 0;
		for (int i = seg.size() - k; i < seg.size(); i++) { if (i > seg.size() - k) L += 3; L += seg[i].size(); }
		if (13 + L <= 40) best = k; else break;
	}
	string r = "root > ... > ";
	for (int i = seg.size() - best; i < seg.size(); i++) { if (i > seg.size() - best) r += " > "; r += seg[i]; }
	return r;
}

bool Engine::textArg(const string& tail, string& out) {
	if (tail.empty() || tail[0] != '"') {
		LF.printerr("text must be inside double quotes"); return false;
	}
	else {
		string r; int i = 1; bool closed = false;
		while (i < tail.size()) {
			char c = tail[i];
			if (c == '\\' && i + 1 < tail.size() && tail[i + 1] == '"') { r += '"'; i += 2; continue; }
			if (c == '"') { closed = true; i++; break; }
			r += c; i++;
		}
		if (!closed || i < tail.size()) {
			LF.printerr("text must be inside double quotes"); return false;
		}
		if (r.size() > 200) {
			LF.printerr("line text is longer than 200 characters");
			return false;
		}
		out = r;
	}
	return true;
}

bool Engine::readAnswer(string& a) {
	if (!input) return false;
	while (input->line(a)) {
		string tr = trimWhitespace(a);
		if (script && (tr.empty() || tr[0] == '#')) continue;
		a = tr;
		if (script) LF.print_wline(a);
		return true;
	}
	return false;
}


void Engine::Run(const string& path) {
	FileInput f(path);
	if (!f.ok) { LF.printerr("cannot open file " + path); return; }
	run(f);
}
