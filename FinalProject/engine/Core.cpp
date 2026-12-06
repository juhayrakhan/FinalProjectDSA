#include "engine.h"

/// complete 


/// only these funcs allowed for shahji to run

void Engine::execute(const string& line) {
	clock++; bool wasOn = checkOn;

	DynamicArray<string> commands; string tail;
	getquoted(line, commands, tail);

	bool isCheck = false;

	if (commands.size() == 0) {
		if (!tail.empty()) LF.printerr("unknown command \"" + tail + "\"");
	}
	else {
		// giant ahh lookup table
		const string& c = commands[0];
		int argcount = commands.size() - 1 + (tail.empty() ? 0 : 1);
		if (c == "check" ||c == "exit") isCheck = true;
		if (c == "pwd") {	if (argcount) LF.usage("pwd");
							else LF.print_wline(currdir->path);}
		else if (c == "cd") {	if (argcount != 1 || !tail.empty()) LF.usage("cd <path>");
								else cd(commands[1]);}
		else if (c == "ls") {	if (!tail.empty())	LF.usage("ls [name|modified|size|ext] [asc|desc]");
								else ls(commands);}
		else if (c == "mkdir") { if (argcount != 1 || !tail.empty()) LF.usage("mkdir <name>");
								else mkdir(commands[1]);}
		else if (c == "new") {	if (argcount != 1 || !tail.empty())	LF.usage("new <name>");
								else New(commands[1]);}
		else if (c == "open") {	if (argcount != 1 || !tail.empty())	LF.usage("open <name>");
								else open(commands[1]); }
		else if (c == "star") {	if (argcount != 1 || !tail.empty()) LF.usage("star <name>");
								else star(commands[1], true); }
		else if (c == "unstar") {if (argcount != 1 || !tail.empty()) LF.usage("unstar <name>"); 
								else star(commands[1], false); }
		else if (c == "props") {if (argcount != 1 || !tail.empty()) LF.usage("props <name>"); 
								else details(commands[1]); }
		else if (c == "rm") {	if (argcount != 1 || !tail.empty()) LF.usage("rm <name>"); 
								else rm(commands[1]); }
		else if (c == "bin") { 	if (argcount) LF.usage("bin"); 
								else movetobin(); }
		else if (c == "restore") {if (argcount != 1 || !tail.empty()) LF.usage("restore <n>");
								else restore(commands[1]); }
		else if (c == "emptybin") { if (argcount) LF.usage("emptybin"); 
									else EmptyBin(); }
		else if (c == "as")		as(commands, tail);
		else if (c == "show") { if (argcount) LF.usage("show"); 
								else Show(); }
		else if (c == "authors") { 	if (argcount) LF.usage("authors"); 
									else Authors(); }
		else if (c == "save") { if (argcount) LF.usage("save"); 
								else Save(); }
		else if (c == "discard") {if (argcount) LF.usage("discard"); 
								else Discard(); }
		else if (c == "tac") {  if (argcount != 1 || !tail.empty()) LF.usage("tac <name>"); 
								else Tac(commands[1]); }
		else if (c == "log") {	if (argcount) LF.usage("log"); 
								else Log(); }
		else if (c == "view") { if (argcount != 1 || !tail.empty()) LF.usage("view <commit>"); 
								else View(commands[1]); }
		else if (c == "fork") { if (argcount != 2 || !tail.empty()) LF.usage("fork <doc> <new-name>"); 
								else Fork(commands[1], commands[2]); }
		else if (c == "common") {if (argcount != 2 || !tail.empty()) LF.usage("common <doc1> <doc2>"); 
								else Common(commands[1], commands[2]); }
		else if (c == "merge") {	if (argcount != 3 || !tail.empty() || commands[2] != "into") LF.usage("merge <incoming> into <current>");
									else Merge(commands[1], commands[3]);}
		else if (c == "search") {if (argcount != 1 || !tail.empty()) LF.usage("search <word> or search <prefix>*"); 
								else Search(commands[1]); }
		else if (c == "backlinks") {if (argcount) LF.usage("backlinks"); 
									else Backlinks(); }
		else if (c == "related") {	if (argcount != 1 || !tail.empty()) LF.usage("related <h>"); 
									else Related(commands[1]); }
		else if (c == "broken") {	if (argcount) LF.usage("broken"); 
									else Broken(); }
		else if (c == "orphans") { 	if (argcount) LF.usage("orphans"); 
									else Orphans(); }
		else if (c == "similar") {	if (argcount < 1 || argcount > 2 || !tail.empty()) LF.usage("similar <k> [percent]"); 
									else Similar(commands); }
		else if (c == "block") {	if (argcount != 1 || !tail.empty()) LF.usage("block <word>"); 
									else Block(commands[1]); }
		else if (c == "unblock") { 	if (argcount != 1 || !tail.empty()) LF.usage("unblock <word>"); 
									else Unblock(commands[1]); }
		else if (c == "blocked") {	if (argcount) LF.usage("blocked"); 
									else Blocked(); }
		else if (c == "fptest") {	if (argcount != 4 || !tail.empty()) LF.usage("fptest <bloom|counting> <m> <k> <n>"); 
									else Fptest(commands[1], commands[2], commands[3], commands[4]); }
		else if (c == "check") {if (argcount != 1 || !tail.empty()) LF.usage("check on|off"); 
								else Check(commands[1]); }
		else if (c == "fuzz") { if (argcount != 2 || !tail.empty()) LF.usage("fuzz <seed> <count>"); 
								else Fuzz(commands[1], commands[2]); }
		else if (c == "run") { 	if (argcount != 1 || !tail.empty()) LF.usage("run <file>"); 
								else { FileInput f(commands[1]); run(f); }}
		else if (c == "exit") { if (argcount) LF.usage("exit"); 
								else { if (checkOn) finishCheck(); exiting = true; } }
		else LF.printerr("unknown command \"" + c + "\"");
	}
	if (wasOn && checkOn && !isCheck && !halted) { checkCount++; runCheck(); }
}

void Engine::run(Input& src) {
	Input* holdcopy = input;
	bool holdstate = script;
	input = &src; script = src.isScript();

	string line;
	while (!exiting && !halted) {
		if (!script) 
			LF.printt(directorystr() + " $ ");

		if (!src.line(line)) {
			if (!script) LF.print_wline("");
			exiting = (script ? exiting : true);
			break; }

		int s;
		for (s = 0; s < line.size() && (line[s] == ' ' || line[s] == '\t'); s++);
		if (s >= line.size() || line[s] == '#') continue;
		if (script) LF.print_wline(directorystr() + " $ " + line);

		execute(line);
	}
	input = holdcopy; script = holdstate;
}

/// not these
string Engine::directorystr() {
	DynamicArray<string> forward;
	for (FileNode* n = currdir; n != files.getRoot(); n = n->parent)
		forward.push(n->name);
	DynamicArray<string> seg;
	seg.push("root");
	for (int i = forward.size() - 1; i >= 0; i--) seg.push(forward[i]);
	if (activedoc) seg.push(activedoc->node->name);

	string full;
	for (int i = 0; i < seg.size(); i++) {
		if (i) full += " > ";
		full += seg[i]; }
	return full;
}

bool Engine::readAnswer(string& a) {
	if (!input) return false;
	while (input->line(a)) {
		string tr = removespace(a);
		if (script && (tr.empty() || tr[0] == '#')) continue;
		a = tr;
		if (script) LF.print_wline(a);
		return true;
	}
	return false;
}
