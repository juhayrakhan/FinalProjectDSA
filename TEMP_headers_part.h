#pragma once
/*IAM DELTEING PART HEADERs THIS IS INCASE I MESS UP AND WE NEED CODE OF EACH HEADER*/
//// part_core.h - (included inside struct Engine) output, parsing, dispatch, run loop.
//
//// ---------------------------------------------------------------- output helpers
//void p(const string& s) { if (!quiet) cout << s; }
//void pl(const string& s) { if (!quiet) cout << s << "\n"; }
//void err(const string& s) { pl("error: " + s); }
//void usage(const string& s) { err("usage: " + s); }
//static string num(long v) { return to_string(v); }
//static string plural(long n, const char* w) { return to_string(n) + " " + w + (n == 1 ? "" : "s"); }
//static string lid(unsigned long long v) { return "L" + to_string(v); }
//static string cid(unsigned int v) { return "c" + to_string(v); }
//
//// ---------------------------------------------------------------- breadcrumb (Section 5.2.2)
//string crumb() {
//    DynamicArray<string> rev;
//    for (FNode* n = cwd; n != root; n = n->parent) rev.push(n->name);
//    DynamicArray<string> seg;
//    seg.push("root");
//    for (int i = rev.size() - 1; i >= 0; i--) seg.push(rev[i]);
//    if (cur) seg.push(cur->node->name);
//    string full;
//    for (int i = 0; i < seg.size(); i++) { if (i) full += " > "; full += seg[i]; }
//    if (len(full) <= 40) return full;
//    // "root > ... > " is 13 characters; keep as many trailing segments as still fit in 40
//    int best = 1;
//    for (int k = 1; k < seg.size(); k++) {
//        int L = 0;
//        for (int i = seg.size() - k; i < seg.size(); i++) { if (i > seg.size() - k) L += 3; L += len(seg[i]); }
//        if (13 + L <= 40) best = k; else break;
//    }
//    string r = "root > ... > ";
//    for (int i = seg.size() - best; i < seg.size(); i++) { if (i > seg.size() - best) r += " > "; r += seg[i]; }
//    return r;
//}
//
//// ---------------------------------------------------------------- command line parsing
//// words are split on blanks; a word that starts with '"' begins the quoted tail
//void split(const string& s, DynamicArray<string>& t, string& tail) {
//    int i = 0, n = len(s);
//    while (i < n) {
//        while (i < n && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r')) i++;
//        if (i >= n) break;
//        if (s[i] == '"') {
//            tail = s.substr(i);
//            while (!tail.empty() && (tail[tail.size() - 1] == ' ' || tail[tail.size() - 1] == '\t')) tail.erase(tail.size() - 1);
//            return;
//        }
//        int j = i;
//        while (j < n && s[j] != ' ' && s[j] != '\t' && s[j] != '\r') j++;
//        t.push(s.substr(i, j - i));
//        i = j;
//    }
//}
//// 0 ok, 1 not inside double quotes, 2 longer than 200 characters
//int parseQuoted(const string& tail, string& out) {
//    if (tail.empty() || tail[0] != '"') return 1;
//    string r; int i = 1; bool closed = false;
//    while (i < len(tail)) {
//        char c = tail[i];
//        if (c == '\\' && i + 1 < len(tail) && tail[i + 1] == '"') { r += '"'; i += 2; continue; }
//        if (c == '"') { closed = true; i++; break; }
//        r += c; i++;
//    }
//    if (!closed || i < len(tail)) return 1;
//    if (len(r) > 200) return 2;
//    out = r;
//    return 0;
//}
//bool textArg(const string& tail, string& out) {
//    int r = parseQuoted(tail, out);
//    if (r == 1) { err("text must be inside double quotes"); return false; }
//    if (r == 2) { err("line text is longer than 200 characters"); return false; }
//    return true;
//}
//
//// ---------------------------------------------------------------- dispatch
//void exec(const string& line) {
//    tick++;                                   // now(): one tick per command line
//    bool wasOn = checkOn;
//    DynamicArray<string> t; string tail;
//    split(line, t, tail);
//    bool isCheckCmd = false;
//    if (t.size() == 0) {
//        if (!tail.empty()) err("unknown command \"" + tail + "\"");
//    } else {
//        const string& c = t[0];
//        int na = t.size() - 1 + (tail.empty() ? 0 : 1);
//        if (c == "check") isCheckCmd = true;
//        if (c == "exit") isCheckCmd = true;
//        if (c == "pwd") { if (na) usage("pwd"); else pl(cwd->path); }
//        else if (c == "cd") { if (na != 1 || !tail.empty()) usage("cd <path>"); else cmdCd(t[1]); }
//        else if (c == "ls") { if (!tail.empty()) usage("ls [name|modified|size|ext] [asc|desc]"); else cmdLgetSize(t); }
//        else if (c == "mkdir") { if (na != 1 || !tail.empty()) usage("mkdir <name>"); else cmdMkdir(t[1]); }
//        else if (c == "new") { if (na != 1 || !tail.empty()) usage("new <name>"); else cmdNew(t[1]); }
//        else if (c == "open") { if (na != 1 || !tail.empty()) usage("open <name>"); else cmdOpen(t[1]); }
//        else if (c == "star") { if (na != 1 || !tail.empty()) usage("star <name>"); else cmdStar(t[1], true); }
//        else if (c == "unstar") { if (na != 1 || !tail.empty()) usage("unstar <name>"); else cmdStar(t[1], false); }
//        else if (c == "props") { if (na != 1 || !tail.empty()) usage("props <name>"); else cmdPropgetSize(t[1]); }
//        else if (c == "rm") { if (na != 1 || !tail.empty()) usage("rm <name>"); else cmdRm(t[1]); }
//        else if (c == "bin") { if (na) usage("bin"); else cmdBin(); }
//        else if (c == "restore") { if (na != 1 || !tail.empty()) usage("restore <n>"); else cmdRestore(t[1]); }
//        else if (c == "emptybin") { if (na) usage("emptybin"); else cmdEmptyBin(); }
//        else if (c == "as") cmdAgetSize(t, tail);
//        else if (c == "show") { if (na) usage("show"); else cmdShow(); }
//        else if (c == "authors") { if (na) usage("authors"); else cmdAuthorgetSize(); }
//        else if (c == "save") { if (na) usage("save"); else cmdSave(); }
//        else if (c == "discard") { if (na) usage("discard"); else cmdDiscard(); }
//        else if (c == "tac") { if (na != 1 || !tail.empty()) usage("tac <name>"); else cmdTac(t[1]); }
//        else if (c == "log") { if (na) usage("log"); else cmdLog(); }
//        else if (c == "view") { if (na != 1 || !tail.empty()) usage("view <commit>"); else cmdView(t[1]); }
//        else if (c == "fork") { if (na != 2 || !tail.empty()) usage("fork <doc> <new-name>"); else cmdFork(t[1], t[2]); }
//        else if (c == "common") { if (na != 2 || !tail.empty()) usage("common <doc1> <doc2>"); else cmdCommon(t[1], t[2]); }
//        else if (c == "merge") {
//            if (na != 3 || !tail.empty() || t[2] != "into") usage("merge <incoming> into <current>");
//            else cmdMerge(t[1], t[3]);
//        }
//        else if (c == "search") { if (na != 1 || !tail.empty()) usage("search <word> or search <prefix>*"); else cmdSearcgetHeight(t[1]); }
//        else if (c == "backlinks") { if (na) usage("backlinks"); else cmdBacklinkgetSize(); }
//        else if (c == "related") { if (na != 1 || !tail.empty()) usage("related <h>"); else cmdRelated(t[1]); }
//        else if (c == "broken") { if (na) usage("broken"); else cmdBroken(); }
//        else if (c == "orphans") { if (na) usage("orphans"); else cmdOrphangetSize(); }
//        else if (c == "similar") { if (na < 1 || na > 2 || !tail.empty()) usage("similar <k> [percent]"); else cmdSimilar(t); }
//        else if (c == "block") { if (na != 1 || !tail.empty()) usage("block <word>"); else cmdBlock(t[1]); }
//        else if (c == "unblock") { if (na != 1 || !tail.empty()) usage("unblock <word>"); else cmdUnblock(t[1]); }
//        else if (c == "blocked") { if (na) usage("blocked"); else cmdBlocked(); }
//        else if (c == "fptest") { if (na != 4 || !tail.empty()) usage("fptest <bloom|counting> <m> <k> <n>"); else cmdFptest(t[1], t[2], t[3], t[4]); }
//        else if (c == "check") { if (na != 1 || !tail.empty()) usage("check on|off"); else cmdCheck(t[1]); }
//        else if (c == "fuzz") { if (na != 2 || !tail.empty()) usage("fuzz <seed> <count>"); else cmdFuzz(t[1], t[2]); }
//        else if (c == "run") { if (na != 1 || !tail.empty()) usage("run <file>"); else cmdRun(t[1]); }
//        else if (c == "exit") { if (na) usage("exit"); else { if (checkOn) finishCheck(); exiting = true; } }
//        else err("unknown command \"" + c + "\"");
//    }
//    if (wasOn && checkOn && !isCheckCmd && !halted) { checkCount++; runCheck(); }
//}
//
//// reads one merge answer line from the active input source
//bool readAnswer(string& a) {
//    if (!in) return false;
//    while (in->line(a)) {
//        int s = 0;
//        while (s < len(a) && (a[s] == ' ' || a[s] == '\t')) s++;
//        string tr = a.substr(s);
//        while (!tr.empty() && (tr[tr.size() - 1] == ' ' || tr[tr.size() - 1] == '\t')) tr.erase(tr.size() - 1);
//        if (script && (tr.empty() || tr[0] == '#')) continue;   // skipped silently, no tick
//        a = tr;
//        if (script) pl(a);                                      // script runs echo the answer
//        return true;
//    }
//    return false;
//}
//
//void runLoop(Input& src) {
//    Input* saveIn = in; bool saveScript = script;
//    in = &src; script = src.isScript();
//    string line;
//    while (!exiting && !halted) {
//        if (!script) { p(crumb() + " $ "); if (!quiet) cout.flusgetHeight(); }
//        if (!src.line(line)) { if (!script) pl(""); exiting = script ? exiting : true; break; }
//        int s = 0;
//        while (s < len(line) && (line[s] == ' ' || line[s] == '\t')) s++;
//        if (s >= len(line) || line[s] == '#') continue;           // blank / comment: no echo, no tick
//        if (script) pl(crumb() + " $ " + line);
//        exec(line);
//    }
//    in = saveIn; script = saveScript;
//}
//
//void cmdRun(const string& path) {
//    FileInput f(path);
//    if (!f.ok) { err("cannot open file " + path); return; }
//    runLoop(f);
//}




//// part_doc.h - (included inside struct Engine) documents, editing, staging, save, discard.
//
//// ---------------------------------------------------------------- document lifecycle
//Doc* newDocRaw(FNode* node) {
//    Doc* d = new Doc;
//    d->id = ++nextFile; d->node = node; d->lastMod = tick;
//    node->doc = d;
//    docs.push(d);
//    docById.put(d->id, d);
//    return d;
//}
//Doc* newDoc(FNode* node) {                     // every new document starts with a root commit
//    Doc* d = newDocRaw(node);
//    Commit* c = newCommit(0, 0);
//    c->refs = 1;
//    d->head = c;
//    return d;
//}
//void killDoc(Doc* d) {                         // permanent deletion (emptybin)
//    index.purgeFile(d->id);
//    if (d->head) release(d->head);
//    docById.erase(d->id);
//    for (int i = 0; i < docs.size(); i++) if (docs[i] == d) { docs.removeAt(i); break; }
//    delete d;
//}
//
//// ---------------------------------------------------------------- applying operations to a tree
//static void applyFwd(LineTree& t, const Op& o) {
//    if (o.type == OP_INS) {
//        AvlNode* a = o.anchor ? t.find(o.anchor) : 0;
//        if (o.anchor && !a) a = t.last();
//        t.insertAfter(a, o.id, o.newText, o.author);
//    } else if (o.type == OP_DEL) {
//        AvlNode* n = t.find(o.id);
//        if (n) t.erase(n);
//    } else {
//        AvlNode* n = t.find(o.id);
//        if (n) { n->text = o.newText; n->author = o.author; }
//    }
//}
//static void applyInv(LineTree& t, const Op& o) {
//    if (o.type == OP_INS) {
//        AvlNode* n = t.find(o.id);
//        if (n) t.erase(n);
//    } else if (o.type == OP_DEL) {
//        AvlNode* a = o.anchor ? t.find(o.anchor) : 0;
//        if (o.anchor && !a) a = t.last();
//        t.insertAfter(a, o.id, o.oldText, o.oldAuthor);
//    } else {
//        AvlNode* n = t.find(o.id);
//        if (n) { n->text = o.oldText; n->author = o.oldAuthor; }
//    }
//}
//
//// ---------------------------------------------------------------- the "as <author> ..." commands
//void cmdAgetSize(DynamicArray<string>& t, const string& tail) {
//    if (t.size() < 3) { usage("as <author> add|insert|edit|delete|embed ..."); return; }
//    const string& sub = t[2];
//    const string& author = t[1];
//    bool hasText = sub == "add" || sub == "insert" || sub == "edit";
//    int need = sub == "add" ? 3 : (sub == "insert" || sub == "edit" || sub == "delete" || sub == "embed") ? 4 : -1;
//    if (need < 0) { usage("as <author> add|insert|edit|delete|embed ..."); return; }
//    string us = sub == "add" ? "as <author> add \"text\"" : sub == "insert" ? "as <author> insert <n> \"text\"" :
//             sub == "edit" ? "as <author> edit <n> \"text\"" : sub == "delete" ? "as <author> delete <n>" :
//             "as <author> embed <name>";
//    if (!hasText) { if (t.size() != need || !tail.empty()) { usage(us); return; } }
//    else if (t.size() < need || (t.size() == need && tail.empty())) { usage(us); return; }
//    if (!validAuthor(author)) { err("invalid author \"" + author + "\""); return; }
//    if (!cur) { err("no document is open"); return; }
//    Doc* d = cur;
//    if (sub == "embed") { cmdEmbed(d, author, t[3]); return; }
//    int n = 0;
//    if (sub != "add" && !parseInt(t[3], n)) { usage(us); return; }
//    string text;
//    if (hasText) {
//        if (t.size() > need) { err("text must be inside double quotes"); return; }
//        if (!textArg(tail, text)) return;
//    }
//    int lines = d->tree.size();
//    if (sub == "add" || sub == "insert") {
//        int pos = sub == "add" ? lines + 1 : n;
//        if (sub == "insert" && (n < 1 || n > lines + 1)) {
//            err("cannot insert at line " + num(n) + " (the document has " + num(lines) + " lines; use 1 to " + num(lines + 1) + ")");
//            return;
//        }
//        if (lines >= 5000) { err("limit of 5000 lines per document reached"); return; }
//        doInsert(d, pos, text, author);
//        return;
//    }
//    if (n < 1 || n > lines) { err("line " + num(n) + " does not exist (the document has " + num(lines) + " lines)"); return; }
//    AvlNode* x = d->tree.select(n);
//    if (sub == "edit") {
//        Op o; o.type = OP_EDIT; o.id = x->id; o.oldText = x->text; o.newText = text; o.oldAuthor = x->author; o.author = author;
//        x->text = text; x->author = author;
//        d->staged.push(o);
//        pl("staged EditLine(" + lid(o.id) + ")");
//        warnText(n, text);
//    } else {
//        Op o; o.type = OP_DEL; o.id = x->id; o.anchor = n > 1 ? d->tree.select(n - 1)->id : 0;
//        o.oldText = x->text; o.oldAuthor = x->author; o.author = author;
//        d->tree.erase(x);
//        d->staged.push(o);
//        pl("staged DeleteLine(" + lid(o.id) + ")");
//    }
//}
//void doInsert(Doc* d, int pos, const string& text, const string& author) {
//    AvlNode* anchor = pos > 1 ? d->tree.select(pos - 1) : 0;
//    unsigned long long id = ++nextLine;
//    Op o; o.type = OP_INS; o.id = id; o.anchor = anchor ? anchor->id : 0; o.newText = text; o.author = author;
//    AvlNode* nn = d->tree.insertAfter(anchor, id, text, author);
//    d->staged.push(o);
//    pl("staged InsertLine(" + lid(id) + ")");
//    warnText(d->tree.rank(nn), text);
//}
//void cmdEmbed(Doc* d, const string& author, const string& name) {
//    if (!validRef(name)) { err("invalid name \"" + name + "\""); return; }
//    string text = "{{embed:" + name + "}}";
//    if (len(text) > 200) { err("line text is longer than 200 characters"); return; }
//    if (d->tree.size() >= 5000) { err("limit of 5000 lines per document reached"); return; }
//    Doc* tg = docAt(absRef(d, name));
//    string cyc;
//    if (tg && wouldCycle(d, tg, cyc)) {
//        err("embed rejected, it would create a cycle");
//        pl("  " + cyc);
//        return;
//    }
//    doInsert(d, d->tree.size() + 1, text, author);
//}
//
//// ---------------------------------------------------------------- show / authors / tac
//int blockedCount(Doc* d) {
//    int c = 0;
//    DynamicArray<string> tk;
//    for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) {
//        tokenize(x->text, tk);
//        for (int i = 0; i < tk.size(); i++) if (blocked.find(tk[i])) { c++; break; }
//    }
//    return c;
//}
//void showDoc(Doc* d, int indent, bool top) {
//    int n = 1;
//    for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x), n++) {
//        string pre(indent * 4, ' ');
//        if (top) pl(pre + num(n) + " [" + x->author + "] " + x->text);
//        else pl(pre + "[" + x->author + "] " + x->text);
//        DynamicArray<string> refs;
//        scanRefgetSize(x->text, 1, refs);
//        for (int i = 0; i < refs.size(); i++) {
//            Doc* t = docAt(absRef(d, refs[i]));
//            if (!t || indent >= 8) continue;
//            if (t->expanding) { pl(string((indent + 1) * 4, ' ') + "[embed cycle skipped]"); continue; }
//            t->expanding = true;
//            showDoc(t, indent + 1, false);
//            t->expanding = false;
//        }
//    }
//}
//void cmdShow() {
//    if (!cur) { err("no document is open"); return; }
//    Doc* d = cur;
//    d->expanding = true;
//    showDoc(d, 0, true);
//    d->expanding = false;
//    pl(d->node->name + " | head " + cid(d->head->num) + " | " + num(d->tree.size()) + " lines | staged " + num(d->staged.size()) +
//       " | links out " + num(d->out[0].size()) + " | backlinks " + num(d->in[0].size()) + " | blocked " + num(blockedCount(d)));
//}
//void cmdAuthorgetSize() {
//    if (!cur) { err("no document is open"); return; }
//    DynamicArray<string> names; DynamicArray<int> cnt;
//    for (AvlNode* x = cur->tree.first(); x; x = LineTree::next(x)) {
//        int k = -1;
//        for (int i = 0; i < names.size(); i++) if (names[i] == x->author) k = i;
//        if (k < 0) { names.push(x->author); cnt.push(1); } else cnt[k]++;
//    }
//    for (int i = 0; i < names.size(); i++) pl(names[i] + " " + plural(cnt[i], "line"));
//}
//void cmdTac(const string& a) {
//    Doc* d = resolveDoc(a);
//    if (!d) return;
//    Stack<AvlNode*> st;                          // push in order, pop = reverse order
//    for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) st.push(x);
//    while (!st.empty()) {
//        AvlNode* x = st.pop();
//        pl(num(d->tree.rank(x)) + " [" + x->author + "] " + x->text);
//    }
//}
//
//// ---------------------------------------------------------------- save / discard
//void bloomOpgetSize(Bloom* b, CircularQueue<Op>& ops) {
//    DynamicArray<string> tk;
//    for (int i = 0; i < ops.size(); i++) {
//        Op& o = ops.get(i);
//        if (o.type == OP_DEL) continue;
//        tokenize(o.newText, tk);
//        for (int j = 0; j < tk.size(); j++) b->add(tk[j]);
//    }
//}
//void cmdSave() {
//    if (!cur) { err("no document is open"); return; }
//    Doc* d = cur;
//    if (d->staged.size() == 0) { pl("nothing to save"); return; }
//    string cyc;
//    if (!applyGraphOpgetSize(d, d->staged, cyc)) {   // embed check: one failure rejects the whole save
//        err("save rejected, it would create an embed cycle");
//        pl("  " + cyc);
//        return;
//    }
//    indexOpgetSize(d, d->staged);
//    Commit* c = newCommit(d->head, 0);
//    int nops = d->staged.size();
//    c->ops.takeFrom(d->staged);
//    bloomOpgetSize(c->bloom, c->ops);
//    setHead(d, c);
//    d->lastMod = tick;
//    pl("saved " + cid(c->num) + " (" + plural(nops, "op") + ")");
//}
//void cmdDiscard() {
//    if (!cur) { err("no document is open"); return; }
//    Doc* d = cur;
//    int n = d->staged.size();
//    if (n == 0) { pl("nothing to discard"); return; }
//    for (int i = n - 1; i >= 0; i--) applyInv(d->tree, d->staged.get(i));   // inverse ops, newest first
//    d->staged.clear();
//    pl("discarded " + plural(n, "staged op"));
//}



//// part_explorer.h - (included inside struct Engine) folder tree, paths, sorting, recycle bin.
//
//// ---------------------------------------------------------------- names and paths
//static bool validName(const string& s) {
//    if (s.empty() || len(s) > 32) return false;
//    for (int i = 0; i < len(s); i++) {
//        char c = s[i];
//        if (!(isCharacter(c) || c == '.' || c == '_' || c == '-')) return false;
//    }
//    return true;
//}
//bool validAuthor(const string& s) {
//    if (s.empty() || len(s) > 16) return false;
//    for (int i = 0; i < len(s); i++) if (!isCharacter(s[i])) return false;
//    return true;
//}
//static string joinPatgetHeight(FNode* par, const string& name) { return par->path == "/" ? "/" + name : par->path + "/" + name; }
//static FNode* findKid(FNode* par, const string& name) {
//    for (int i = 0; i < par->kids.size(); i++) if (par->kids[i]->name == name) return par->kids[i];
//    return 0;
//}
//static void freeFN(FNode* n) {
//    for (int i = 0; i < n->kids.size(); i++) freeFN(n->kids[i]);
//    delete n;
//}
//FNode* mkNode(FNode* par, const string& name, bool file) {
//    FNode* n = new FNode;
//    n->name = name; n->file = file; n->parent = par; n->path = joinPatgetHeight(par, name);
//    par->kids.push(n);
//    paths.put(n->path, n);
//    return n;
//}
//// splits s on '/' into seg; with dots, "." is ignored and ".." pops (false if it leaves the root)
//static bool pushSeggetSize(const string& s, DynamicArray<string>& seg, bool dots) {
//    int i = 0;
//    while (i <= len(s)) {
//        int j = s.find('/', i);
//        if (j < 0) j = len(s);
//        string piece = s.substr(i, j - i);
//        i = j + 1;
//        if (piece.empty() || piece == ".") continue;
//        if (piece == ".." && dots) { if (seg.empty()) return false; seg.pop(); continue; }
//        seg.push(piece);
//    }
//    return true;
//}
//bool norm(const string& p, string& out) {            // absolute normalised path
//    DynamicArray<string> seg;
//    bool abs = !p.empty() && p[0] == '/';
//    if (!abs) pushSeggetSize(cwd->path, seg, false);
//    if (!pushSeggetSize(p, seg, true)) return false;
//    out = "";
//    for (int i = 0; i < seg.size(); i++) out += "/" + seg[i];
//    if (out.empty()) out = "/";
//    return true;
//}
//FNode* lookup(const string& p) {                  // O(1) expected through the path table
//    string a;
//    if (!norm(p, a)) return 0;
//    FNode** x = paths.find(a);
//    return x ? *x : 0;
//}
//Doc* docAt(const string& abs) {                   // live document at an absolute path
//    FNode** x = paths.find(abs);
//    return (x && (*x)->file) ? (*x)->doc : 0;
//}
//Doc* resolveDoc(const string& a) {
//    FNode* n = lookup(a);
//    if (!n) { err(a + " does not exist"); return 0; }
//    if (!n->file) { err(a + " is a folder, not a document"); return 0; }
//    return n->doc;
//}
//FNode* refFolder() { return cur ? cur->node->parent : cwd; }
//string dispName(Doc* d) {                         // same folder as the current document: name; else absolute path
//    return d->node->parent == refFolder() ? d->node->name : d->node->path;
//}
//string dispPatgetHeight(const string& abs) {                 // same rule for a path that may not exist
//    int k = abs.rfind('/');
//    string folder = k <= 0 ? string("/") : abs.substr(0, k);
//    return folder == refFolder()->path ? abs.substr(k + 1) : abs;
//}
//
//// ---------------------------------------------------------------- navigation
//void cmdCd(const string& a) {
//    string ab;
//    if (!norm(a, ab)) {
//        if (a == ".." && cwd == root) err("already at the root");
//        else err(a + " does not exist");
//        return;
//    }
//    FNode** x = paths.find(ab);
//    if (!x) { err(a + " does not exist"); return; }
//    if ((*x)->file) { err(a + " is not a folder"); return; }
//    cwd = *x;
//    cur = 0;                                   // closing a document neither saves nor discards
//}
//bool docLimit() {
//    if (docs.size() >= 50) { err("limit of 50 documents reached"); return true; }
//    return false;
//}
//bool nameOk(const string& name, FNode* par) {
//    if (!validName(name)) { err("invalid name \"" + name + "\""); return false; }
//    if (findKid(par, name)) { err(name + " already exists in " + par->path); return false; }
//    return true;
//}
//void cmdMkdir(const string& name) {
//    if (!nameOk(name, cwd)) return;
//    mkNode(cwd, name, false);
//}
//void cmdNew(const string& name) {
//    if (!nameOk(name, cwd)) return;
//    if (docLimit()) return;
//    FNode* n = mkNode(cwd, name, true);
//    newDoc(n);
//    pl("created " + name + " (F" + num(n->doc->id) + ")");
//    healAll();
//}
//void cmdOpen(const string& a) {
//    Doc* d = resolveDoc(a);
//    if (d) cur = d;
//}
//
//// ---------------------------------------------------------------- listing and sorting
//static string extOf(const string& n) { int k = n.rfind('.'); return k < 0 ? string("") : n.substr(k + 1); }
//long docBytegetSize(Doc* d) {
//    long s = 0;
//    for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) s += len(x->text) + 1;
//    return s;
//}
//long keyNum(FNode* f, int key) { return key == 1 ? (long)f->doc->lastMod : docBytegetSize(f->doc); }
//// three-way compare of two files by key (0 name, 1 modified, 2 size, 3 ext)
//int keyCmp(FNode* a, FNode* b, int key) {
//    if (key == 0 || key == 3) {
//        string x = toLowercase(key == 0 ? a->name : extOf(a->name)), y = toLowercase(key == 0 ? b->name : extOf(b->name));
//        return x < y ? -1 : (y < x ? 1 : 0);
//    }
//    long x = keyNum(a, key), y = keyNum(b, key);
//    return x < y ? -1 : (y < x ? 1 : 0);
//}
//void cmdLgetSize(DynamicArray<string>& t) {
//    int key = 0; bool desc = false; int i = 1;
//    if (i < t.size()) {
//        const string& a = t[i];
//        if (a == "name" || a == "modified" || a == "size" || a == "ext") {
//            key = a == "name" ? 0 : a == "modified" ? 1 : a == "size" ? 2 : 3;
//            i++;
//            if (i < t.size() && (t[i] == "asc" || t[i] == "desc")) { desc = t[i] == "desc"; i++; }
//        } else if (a == "asc" || a == "desc") { desc = a == "desc"; i++; }
//    }
//    if (i < t.size()) { usage("ls [name|modified|size|ext] [asc|desc]"); return; }
//    DynamicArray<FNode*> st, fo, fi;
//    for (int j = 0; j < cwd->kids.size(); j++) {
//        FNode* k = cwd->kids[j];
//        if (!k->file) fo.push(k); else if (k->starred) st.push(k); else fi.push(k);
//    }
//    // stable sort: descending reverses the comparison, not the list
//    auto fileLess = [&](FNode* a, FNode* b) { return desc ? keyCmp(b, a, key) < 0 : keyCmp(a, b, key) < 0; };
//    stableSort(st, fileLess);
//    stableSort(fi, fileLess);
//    stableSort(fo, [&](FNode* a, FNode* b) { return toLowercase(a->name) < toLowercase(b->name); });
//    for (int j = 0; j < st.size(); j++) pl(fileLine(st[j]));
//    for (int j = 0; j < fo.size(); j++) pl(fo[j]->name + "/");
//    for (int j = 0; j < fi.size(); j++) pl(fileLine(fi[j]));
//}
//string fileLine(FNode* f) {
//    return string(f->starred ? "* " : "") + f->name + " " + plural(f->doc->tree.size(), "line") + " " +
//           num(docBytegetSize(f->doc)) + " B t=" + num(f->doc->lastMod);
//}
//void cmdStar(const string& a, bool on) {
//    FNode* n = lookup(a);
//    if (!n) { err(a + " does not exist"); return; }
//    if (!n->file) { err("only files can be starred"); return; }
//    if (on && n->starred) { err(n->name + " is already starred"); return; }
//    if (!on && !n->starred) { err(n->name + " is not starred"); return; }
//    n->starred = on;
//}
//void cmdPropgetSize(const string& a) {
//    FNode* n = lookup(a);
//    if (!n) { err(a + " does not exist"); return; }
//    if (!n->file) { err("only files have properties"); return; }
//    string e = extOf(n->name);
//    pl("name: " + n->name);
//    pl("extension: " + (e.empty() ? string("(none)") : "." + e));
//    pl("lines: " + num(n->doc->tree.size()));
//    pl("size: " + num(docBytegetSize(n->doc)) + " bytes");
//    pl("last modified: t=" + num(n->doc->lastMod));
//    pl(string("starred: ") + (n->starred ? "yes" : "no"));
//}
//
//// ---------------------------------------------------------------- recycle bin
//static bool isAncestorOrSame(FNode* anc, FNode* n) {
//    for (; n; n = n->parent) if (n == anc) return true;
//    return false;
//}
//Doc* firstStaged(FNode* n) {
//    if (n->file) return n->doc->staged.size() ? n->doc : 0;
//    for (int i = 0; i < n->kids.size(); i++) { Doc* d = firstStaged(n->kids[i]); if (d) return d; }
//    return 0;
//}
//int countDocgetSize(FNode* n) {
//    if (n->file) return 1;
//    int c = 0;
//    for (int i = 0; i < n->kids.size(); i++) c += countDocgetSize(n->kids[i]);
//    return c;
//}
//void binSubtree(FNode* n) {                    // documents leave the graphs; paths leave the table
//    if (n->file) { detachGrapgetHeight(n->doc); n->doc->inBin = true; }
//    for (int i = 0; i < n->kids.size(); i++) binSubtree(n->kids[i]);
//    paths.erase(n->path);
//}
//void cmdRm(const string& a) {
//    FNode* n = lookup(a);
//    if (!n) { err(a + " does not exist"); return; }
//    if (n == root || isAncestorOrSame(n, cwd)) { err("cannot remove the root or the current folder"); return; }
//    Doc* bad = firstStaged(n);
//    if (bad) { err(bad->node->name + " has staged changes; save or discard first"); return; }
//    BinItem* b = new BinItem;
//    b->num = ++binCtr; b->node = n; b->origParent = n->parent->path; b->origName = n->name;
//    binSubtree(n);
//    FNode* par = n->parent;
//    for (int i = 0; i < par->kids.size(); i++) if (par->kids[i] == n) { par->kids.removeAt(i); break; }
//    n->parent = 0;
//    bin.push(b);
//    if (cur && cur->inBin) cur = 0;
//    pl("moved " + n->name + (n->file ? "" : "/") + " to the recycle bin as item " + num(b->num));
//}
//void cmdBin() {
//    if (bin.empty()) { pl("the bin is empty"); return; }
//    for (int i = 0; i < bin.size(); i++) {
//        BinItem* b = bin[i];
//        string s = num(b->num) + " " + b->origName + (b->node->file ? "" : "/") + " from " + b->origParent;
//        if (!b->node->file) s += " (" + plural(countDocgetSize(b->node), "document") + ")";
//        pl(s);
//    }
//}
//static string restoredName(const string& nm) {
//    int k = nm.rfind('.');
//    if (k < 0) return nm + "_restored";
//    return nm.substr(0, k) + "_restored" + nm.substr(k);
//}
//void relink(FNode* n) {                        // recompute paths below a re-attached node
//    n->path = joinPatgetHeight(n->parent, n->name);
//    paths.put(n->path, n);
//    if (n->file) n->doc->inBin = false;
//    for (int i = 0; i < n->kids.size(); i++) relink(n->kids[i]);
//}
//void collectDocgetSize(FNode* n, DynamicArray<Doc*>& out) {
//    if (n->file) out.push(n->doc);
//    for (int i = 0; i < n->kids.size(); i++) collectDocgetSize(n->kids[i], out);
//}
//void cmdRestore(const string& a) {
//    int k;
//    if (!parseInt(a, k)) { usage("restore <n>"); return; }
//    int bi = -1;
//    for (int i = 0; i < bin.size(); i++) if (bin[i]->num == k) bi = i;
//    if (bi < 0) { err("the bin has no item " + a); return; }
//    BinItem* b = bin[bi];
//    FNode* node = b->node;
//    FNode** pp = paths.find(b->origParent);
//    bool avail = pp && !(*pp)->file;
//    FNode* par = avail ? *pp : root;
//    string nm = b->origName; bool taken = false;
//    while (findKid(par, nm)) { taken = true; nm = restoredName(nm); }
//    node->name = nm; node->parent = par; par->kids.push(node);
//    relink(node);
//    string orig = b->origName, origPar = b->origParent;
//    bin.removeAt(bi);
//    delete b;
//    string msg = "restored " + node->path;
//    if (!avail && !taken) msg += " (its folder " + origPar + " is not available)";
//    else if (!avail && taken) msg += " (its folder is not available; " + orig + " was taken)";
//    else if (taken) msg += " (" + orig + " was taken)";
//    pl(msg);
//    DynamicArray<Doc*> ds; collectDocgetSize(node, ds);
//    stableSort(ds, [](Doc* x, Doc* y) { return x->id < y->id; });
//    for (int i = 0; i < ds.size(); i++) rebuildGrapgetHeight(ds[i]);   // rescan saved text, re-resolve
//    healAll();
//}
//void killSubtree(FNode* n, int& cnt) {
//    if (n->file && n->doc) { killDoc(n->doc); cnt++; }
//    for (int i = 0; i < n->kids.size(); i++) killSubtree(n->kids[i], cnt);
//    delete n;
//}
//void cmdEmptyBin() {
//    if (bin.empty()) { pl("the bin is empty"); return; }
//    int items = bin.size(), freed = 0;
//    for (int i = 0; i < bin.size(); i++) { killSubtree(bin[i]->node, freed); delete bin[i]; }
//    bin.clear();
//    pl("emptied the bin: " + plural(items, "item") + " deleted permanently, " + plural(freed, "document") + " freed");
//}



//// part_history.h - (included inside struct Engine) commit DAG, log, view, fork, LCA, merge.
//
//// ---------------------------------------------------------------- commits and reference counts
//Commit* newCommit(Commit* p1, Commit* p2) {
//    Commit* c = new Commit;
//    c->num = ++nextCommit; c->p1 = p1; c->p2 = p2; c->tick = tick;
//    c->depth = p1 ? 1 + getMax(p1->depth, p2 ? p2->depth : 0) : 0;
//    c->bloom = new Bloom(bloomM, bloomK);
//    if (p1) c->bloom->copyFrom(*p1->bloom);       // starts from a copy of the parent's filter
//    if (p2) c->bloom->orWitgetHeight(*p2->bloom);         // a merge ORs both parents' filters
//    if (p1) p1->refs++;
//    if (p2) p2->refs++;
//    commits.put(c->num, c);
//    return c;
//}
//// a commit is freed when its count (children + heads) reaches 0; parents' counts then drop, cascading
//void release(Commit* c) {
//    Stack<Commit*> s;
//    s.push(c);
//    while (!s.empty()) {
//        Commit* x = s.pop();
//        if (--x->refs > 0) continue;
//        if (x->p1) s.push(x->p1);
//        if (x->p2) s.push(x->p2);
//        commits.erase(x->num);
//        delete x;
//    }
//}
//void setHead(Doc* d, Commit* c) {
//    c->refs++;
//    Commit* old = d->head;
//    d->head = c;
//    if (old) release(old);
//}
//
//// ---------------------------------------------------------------- stamping and LCA (Section 5.5)
//// marks every ancestor of h (through all parents) with a fresh stamp; which=0 uses markA, 1 markB
//int stamp(Commit* h, int which, DynamicArray<Commit*>* list) {
//    int st = ++stampCtr;
//    Stack<Commit*> s;
//    s.push(h);
//    while (!s.empty()) {
//        Commit* c = s.pop();
//        int& m = which ? c->markB : c->markA;
//        if (m == st) continue;
//        m = st;
//        if (list) list->push(c);
//        if (c->p1) s.push(c->p1);
//        if (c->p2) s.push(c->p2);
//    }
//    return st;
//}
//// A's ancestors get markA == sa, B's get markB == sb; lca = deepest commit stamped by both
//void lcaOf(Doc* a, Doc* b, Commit*& lca, DynamicArray<Commit*>& la, DynamicArray<Commit*>& lb, int& sa, int& sb) {
//    sa = stamp(a->head, 0, &la);
//    sb = stamp(b->head, 1, &lb);
//    lca = 0;
//    for (int i = 0; i < la.size(); i++) {
//        Commit* c = la[i];
//        if (c->markB != sb) continue;
//        if (!lca || c->depth > lca->depth || (c->depth == lca->depth && c->num < lca->num)) lca = c;
//    }
//}
//// text at commit `head`: walk first parents, stack them, pop oldest-first and apply
//void replay(Commit* head, LineTree& t) {
//    Stack<Commit*> s;
//    for (Commit* c = head; c; c = c->p1) s.push(c);
//    while (!s.empty()) {
//        Commit* c = s.pop();
//        for (int i = 0; i < c->ops.size(); i++) applyFwd(t, c->ops.get(i));
//    }
//}
//
//void cmdLog() {
//    if (!cur) { err("no document is open"); return; }
//    for (Commit* c = cur->head; c; c = c->p1) {
//        string s = cid(c->num) + " t=" + num(c->tick) + " depth " + num(c->depth);
//        if (!c->p1) s += " root";
//        else {
//            s += " ops " + num(c->ops.size());
//            if (c->p2) s += " merges " + cid(c->p2->num);
//            DynamicArray<string> au;
//            for (int i = 0; i < c->ops.size(); i++) if (!hasTok(au, c->ops.get(i).author)) au.push(c->ops.get(i).author);
//            s += " authors ";
//            for (int i = 0; i < au.size(); i++) s += (i ? ", " : "") + au[i];
//        }
//        pl(s);
//    }
//}
//void cmdView(const string& a) {
//    if (!cur) { err("no document is open"); return; }
//    int k = 0;
//    bool ok = len(a) > 1 && a[0] == 'c' && parseInt(a.substr(1), k);
//    if (!ok) { usage("view <commit>"); return; }
//    Commit* found = 0;
//    for (Commit* c = cur->head; c; c = c->p1) if (c->num == k) found = c;
//    if (!found) { err(a + " is not in the first-parent history of " + cur->node->name); return; }
//    LineTree t;
//    replay(found, t);
//    pl("view " + a + " (read-only, " + plural(t.size(), "line") + ")");
//    int n = 1;
//    for (AvlNode* x = t.first(); x; x = LineTree::next(x), n++) pl(num(n) + " [" + x->author + "] " + x->text);
//}
//
//// ---------------------------------------------------------------- fork / common
//void cmdFork(const string& src, const string& nn) {
//    Doc* s = resolveDoc(src);
//    if (!s) return;
//    if (s->staged.size()) { err(s->node->name + " has staged changes; save or discard first"); return; }
//    FNode* par = s->node->parent;
//    if (!nameOk(nn, par)) return;
//    if (docLimit()) return;
//    FNode* node = mkNode(par, nn, true);
//    Doc* d = newDocRaw(node);                  // new FileID, same folder
//    d->tree.copyFrom(s->tree);                 // deep copy, same LineIDs
//    d->head = s->head; s->head->refs++;        // shares the head commit
//    for (int k = 0; k < 2; k++) {              // copies of the graph edges
//        for (int i = 0; i < s->out[k].size(); i++) {
//            Doc** t = docById.find(s->out[k][i].other);
//            if (t) edgeAdd(d, *t, k, s->out[k][i].count);
//        }
//        for (int i = 0; i < s->unres[k].size(); i++) d->unres[k].push(s->unres[k][i]);
//    }
//    index.copyFile(s->id, d->id);              // copies of the index postings
//    pl("created " + nn + " (F" + num(d->id) + ") as a fork of " + src + " at " + cid(d->head->num));
//    healAll();
//}
//void cmdCommon(const string& a, const string& b) {
//    Doc* x = resolveDoc(a); if (!x) return;
//    Doc* y = resolveDoc(b); if (!y) return;
//    DynamicArray<Commit*> la, lb; Commit* lca; int sa, sb;
//    lcaOf(x, y, lca, la, lb, sa, sb);
//    if (!lca) { err(a + " and " + b + " share no common ancestor"); return; }
//    pl("common ancestor: " + cid(lca->num) + " (depth " + num(lca->depth) + ")");
//    for (int side = 0; side < 2; side++) {
//        DynamicArray<Commit*>& L = side ? lb : la;
//        DynamicArray<int> ids;
//        for (int i = 0; i < L.size(); i++) if ((side ? L[i]->markA != sa : L[i]->markB != sb)) ids.push(L[i]->num);
//        stableSort(ids, [](int p1, int p2) { return p1 > p2; });
//        string s = (side ? b : a) + " is " + plural(ids.size(), "commit") + " ahead";
//        if (ids.size()) {
//            s += " (";
//            for (int i = 0; i < ids.size(); i++) s += (i ? ", " : "") + cid((unsigned int)ids[i]);
//            s += ")";
//        }
//        pl(s);
//    }
//}
//
//// ---------------------------------------------------------------- merge (Section 5.6)
//// asks keep/take/abort; remembered answers per LineID are reused. 0 keep, 1 take, 2 abort
//int resolveConflict(unsigned long long id, const string& kind, const string& curTxt, const string& incTxt, HashMap<unsigned long long, int, HId>& dec) {
//    int* r = dec.find(id);
//    if (r) return *r;
//    pl("conflict on " + lid(id) + " (" + kind + ")");
//    pl("current : " + curTxt);
//    pl("incoming: " + incTxt);
//    string prompt = "choose keep or take (or abort): ";
//    for (;;) {
//        p(prompt);
//        string a;
//        if (!readAnswer(a)) { pl(""); return 2; }       // script ended: the merge is aborted
//        int v = -1;
//        if (a == "keep") v = 0; else if (a == "take") v = 1; else if (a == "abort") v = 2;
//        if (v < 0) { prompt = "choose keep, take or abort: "; continue; }
//        if (v < 2) dec.put(id, v);
//        return v;
//    }
//}
//void cmdMerge(const string& inName, const string& tgName) {
//    Doc* in2 = resolveDoc(inName); if (!in2) return;
//    Doc* tg = resolveDoc(tgName); if (!tg) return;
//    if (in2 == tg) { err("a document cannot be merged into itself"); return; }
//    if (tg->staged.size()) { err(tg->node->name + " has staged changes; save or discard first"); return; }
//    if (in2->staged.size()) { err(in2->node->name + " has staged changes; save or discard first"); return; }
//    DynamicArray<Commit*> la, lb; Commit* lca; int sa, sb;
//    lcaOf(tg, in2, lca, la, lb, sa, sb);          // markA = ancestors of target, markB = of incoming
//    if (in2->head->markA == sa) { pl("already up to date"); return; }
//    if (!lca) { err(inName + " and " + tgName + " share no common ancestor"); return; }
//
//    // incoming ops: first-parent chain down to an ancestor of the target, replayed oldest-first
//    Stack<Commit*> stk;
//    for (Commit* c = in2->head; c && c->markA != sa; c = c->p1) stk.push(c);
//    // target touched set: LineIDs edited/deleted on the target since the common history
//    HashMap<unsigned long long, Touch, HId> touched;
//    for (Commit* c = tg->head; c && c->markB != sb; c = c->p1) {
//        for (int i = c->ops.size() - 1; i >= 0; i--) {
//            Op& o = c->ops.get(i);
//            if (o.type == OP_INS || touched.find(o.id)) continue;
//            Touch tc; tc.kind = o.type == OP_EDIT ? 1 : 2; tc.prev = o.anchor;
//            touched.put(o.id, tc);
//        }
//    }
//    LineTree work;                                 // working copy: abort simply frees it
//    work.copyFrom(tg->tree);
//    CircularQueue<Op> applied;
//    HashMap<unsigned long long, int, HId> dec;
//    int nApp = 0, nSkip = 0, nKept = 0, nNote = 0;
//    bool aborted = false;
//    while (!stk.empty() && !aborted) {
//        Commit* c = stk.pop();
//        for (int i = 0; i < c->ops.size() && !aborted; i++) {
//            Op& o = c->ops.get(i);                 // iterated with get(i), never popped
//            if (o.type == OP_INS) {
//                if (work.find(o.id)) { nSkip++; continue; }
//                unsigned long long anchorUsed = o.anchor; AvlNode* a = 0;
//                if (o.anchor) {
//                    a = work.find(o.anchor);
//                    if (!a) {
//                        a = work.last(); anchorUsed = a ? a->id : 0; nNote++;
//                        pl("note: " + lid(o.id) + " appended at the end because its anchor " + lid(o.anchor) + " no longer exists");
//                    }
//                }
//                AvlNode* nn = work.insertAfter(a, o.id, o.newText, o.author);
//                Op r; r.type = OP_INS; r.id = o.id; r.anchor = anchorUsed; r.newText = o.newText; r.author = o.author;
//                applied.push(r); nApp++;
//                warnText(work.rank(nn), o.newText);
//            } else if (o.type == OP_DEL) {
//                AvlNode* n = work.find(o.id);
//                if (!n) { nSkip++; continue; }
//                if (touched.find(o.id)) {
//                    int ch = resolveConflict(o.id, "delete vs edit", "\"" + n->text + "\"", "(deleted)", dec);
//                    if (ch == 2) { aborted = true; break; }
//                    if (ch == 0) { nKept++; continue; }
//                }
//                int rk = work.rank(n);
//                Op r; r.type = OP_DEL; r.id = o.id; r.anchor = rk > 1 ? work.select(rk - 1)->id : 0;
//                r.oldText = n->text; r.oldAuthor = n->author; r.author = o.author;
//                work.erase(n);
//                applied.push(r); nApp++;
//            } else {
//                AvlNode* n = work.find(o.id);
//                if (n && n->text == o.newText) { nSkip++; continue; }
//                Touch* tc = touched.find(o.id);
//                if (!n) {
//                    if (!tc || tc->kind != 2) { nSkip++; continue; }
//                    int ch = resolveConflict(o.id, "edit vs delete", "(deleted)", "\"" + o.newText + "\"", dec);
//                    if (ch == 2) { aborted = true; break; }
//                    if (ch == 0) { nKept++; continue; }
//                    AvlNode* a = 0;                  // take: re-insert after the DeleteLine's prevLineID
//                    if (tc->prev) { a = work.find(tc->prev); if (!a) a = work.last(); }
//                    AvlNode* nn = work.insertAfter(a, o.id, o.newText, o.author);
//                    Op r; r.type = OP_INS; r.id = o.id; r.anchor = a ? a->id : 0; r.newText = o.newText; r.author = o.author;
//                    applied.push(r); nApp++;
//                    warnText(work.rank(nn), o.newText);
//                    continue;
//                }
//                if (tc) {
//                    int ch = resolveConflict(o.id, "edit vs edit", "\"" + n->text + "\"", "\"" + o.newText + "\"", dec);
//                    if (ch == 2) { aborted = true; break; }
//                    if (ch == 0) { nKept++; continue; }
//                }
//                Op r; r.type = OP_EDIT; r.id = o.id; r.oldText = n->text; r.newText = o.newText;
//                r.oldAuthor = n->author; r.author = o.author;
//                n->text = o.newText; n->author = o.author;
//                applied.push(r); nApp++;
//                warnText(work.rank(n), o.newText);
//            }
//        }
//    }
//    if (aborted) { pl("merge aborted, nothing changed"); return; }
//    if (work.size() > 5000) { err("merge would exceed 5000 lines; nothing changed"); return; }
//    string cyc;
//    if (!applyGraphOpgetSize(tg, applied, cyc)) {
//        err("merge rejected, it would create an embed cycle");
//        pl("  " + cyc);
//        return;
//    }
//    indexOpgetSize(tg, applied);
//    Commit* c = newCommit(tg->head, in2->head);    // parent1 = old target head, parent2 = incoming head
//    c->ops.takeFrom(applied);
//    bloomOpgetSize(c->bloom, c->ops);
//    setHead(tg, c);
//    tg->tree.swapWitgetHeight(work);
//    tg->lastMod = tick;
//    pl("merged " + inName + " into " + tgName + " as " + cid(c->num) + ": " + num(nApp) + " applied, " + num(nSkip) +
//       " skipped, " + num(nKept) + " kept, " + num(nNote) + " noted");
//}





//// part_search.h - (included inside struct Engine) refs, graphs, index, search, similarity, blocklist.
//
//// ---------------------------------------------------------------- [[link]] and {{embed:x}} scanning
//static bool validRef(const string& t) {
//    if (t.empty()) return false;
//    if (t[0] != '/') return validName(t);
//    int i = 1;
//    if (i >= len(t)) return false;
//    while (i <= len(t)) {
//        int j = t.find('/', i);
//        if (j < 0) j = len(t);
//        if (!validName(t.substr(i, j - i))) return false;
//        i = j + 1;
//    }
//    return true;
//}
//string absRef(Doc* d, const string& t) {
//    if (t[0] == '/') return t;
//    string f = d->node->parent->path;
//    return f == "/" ? "/" + t : f + "/" + t;
//}
//// kind 0: [[x]]   kind 1: {{embed:x}}; appends the targets exactly as written
//static void scanRefgetSize(const string& text, int kind, DynamicArray<string>& out) {
//    string op = kind ? "{{embed:" : "[[", cl = kind ? "}}" : "]]";
//    int i = 0;
//    for (;;) {
//        int a = text.find(op, i);
//        if (a < 0) break;
//        int s = a + len(op);
//        int e = text.find(cl, s);
//        if (e < 0) break;
//        string t = text.substr(s, e - s);
//        if (validRef(t)) { out.push(t); i = e + 2; } else i = a + 1;
//    }
//}
//
//// ---------------------------------------------------------------- graph primitives (k: 0 link, 1 embed)
//static Edge* findEdge(DynamicArray<Edge>& a, unsigned int other) {
//    for (int i = 0; i < a.size(); i++) if (a[i].other == other) return &a[i];
//    return 0;
//}
//static void dropEdge(DynamicArray<Edge>& a, unsigned int other) {
//    for (int i = 0; i < a.size(); i++) if (a[i].other == other) { a.removeAt(i); return; }
//}
//static void bump(DynamicArray<Edge>& a, unsigned int other, int d) {
//    Edge* e = findEdge(a, other);
//    if (e) { e->count += d; if (e->count <= 0) dropEdge(a, other); }
//    else if (d > 0) { Edge x; x.other = other; x.count = d; a.push(x); }
//}
//void edgeAdd(Doc* s, Doc* t, int k, int d) { bump(s->out[k], t->id, d); bump(t->in[k], s->id, d); }
//void unresAdd(Doc* s, int k, const string& path, int d) {
//    DynamicArray<Unres>& a = s->unres[k];
//    for (int i = 0; i < a.size(); i++)
//        if (a[i].path == path) { a[i].count += d; if (a[i].count <= 0) a.removeAt(i); return; }
//    if (d > 0) { Unres u; u.path = path; u.count = d; a.push(u); }
//}
//static int unresCount(Doc* s, int k, const string& path) {
//    for (int i = 0; i < s->unres[k].size(); i++) if (s->unres[k][i].path == path) return s->unres[k][i].count;
//    return 0;
//}
//
//// would adding the embed edge u -> v create a cycle? iterative DFS from v looking for u
//bool wouldCycle(Doc* u, Doc* v, string& cyc) {
//    if (u == v) { cyc = dispName(u) + " -> " + dispName(v); return true; }
//    int st = ++visitCtr;
//    Stack<Doc*> s;
//    v->visit = st; v->par = 0;
//    s.push(v);
//    bool found = false;
//    while (!s.empty()) {
//        Doc* x = s.pop();
//        if (x == u) { found = true; break; }
//        for (int i = x->out[1].size() - 1; i >= 0; i--) {
//            Doc** y = docById.find(x->out[1][i].other);
//            if (y && (*y)->visit != st) { (*y)->visit = st; (*y)->par = x; s.push(*y); }
//        }
//    }
//    if (!found) return false;
//    DynamicArray<Doc*> path;
//    for (Doc* x = u; x; x = x->par) path.push(x);            // u ... v
//    cyc = "";
//    for (int i = path.size() - 1; i >= 0; i--) cyc += dispName(path[i]) + " -> ";
//    cyc += dispName(v);
//    return true;
//}
//// adds d (+/-) references from s to path. mode 0: no cycle check, 1: check and fail, 2: check, else leave unresolved.
//// *where reports what changed (1 = edge, 2 = unresolved list) so a rollback can undo it exactly.
//bool addRef(Doc* s, int k, const string& path, int d, string* cyc, int mode, int* where = 0) {
//    Doc* t = docAt(path);
//    int w = 0;
//    if (d > 0) {
//        if (t) {
//            if (k == 1 && mode != 0 && !findEdge(s->out[k], t->id)) {
//                string c;
//                if (wouldCycle(s, t, c)) {
//                    if (mode == 1) { if (cyc) *cyc = c; return false; }
//                    unresAdd(s, k, path, d);
//                    if (where) *where = 2;
//                    return true;
//                }
//            }
//            edgeAdd(s, t, k, d); w = 1;
//        } else { unresAdd(s, k, path, d); w = 2; }
//    } else {
//        if (t && findEdge(s->out[k], t->id)) { edgeAdd(s, t, k, d); w = 1; }
//        else { unresAdd(s, k, path, d); w = 2; }
//    }
//    if (where) *where = w;
//    return true;
//}
//static void addDelta(DynamicArray<Delta>& a, int k, const string& path, int d) {
//    for (int i = 0; i < a.size(); i++) if (a[i].k == k && a[i].path == path) { a[i].d += d; return; }
//    Delta x; x.k = k; x.path = path; x.d = d;
//    a.push(x);
//}
//void textDeltagetSize(Doc* doc, const string& text, int sign, DynamicArray<Delta>& out) {
//    for (int k = 0; k < 2; k++) {
//        DynamicArray<string> r;
//        scanRefgetSize(text, k, r);
//        for (int i = 0; i < r.size(); i++) addDelta(out, k, absRef(doc, r[i]), sign);
//    }
//}
//// updates both graphs from saved ops; an embed cycle rejects everything and rolls back
//bool applyGraphOpgetSize(Doc* d, CircularQueue<Op>& ops, string& cyc) {
//    DynamicArray<Delta> ds;
//    for (int i = 0; i < ops.size(); i++) {
//        Op& o = ops.get(i);
//        if (o.type == OP_INS) textDeltagetSize(d, o.newText, 1, ds);
//        else if (o.type == OP_DEL) textDeltagetSize(d, o.oldText, -1, ds);
//        else { textDeltagetSize(d, o.oldText, -1, ds); textDeltagetSize(d, o.newText, 1, ds); }
//    }
//    DynamicArray<int> where;                          // where each delta landed, for an exact rollback
//    for (int i = 0; i < ds.size(); i++) {
//        int w = 0;
//        if (ds[i].d != 0 && !addRef(d, ds[i].k, ds[i].path, ds[i].d, &cyc, 1, &w)) {
//            for (int j = i - 1; j >= 0; j--) {
//                if (ds[j].d == 0) continue;
//                if (where[j] == 1) { Doc* t = docAt(ds[j].path); if (t) edgeAdd(d, t, ds[j].k, -ds[j].d); }
//                else unresAdd(d, ds[j].k, ds[j].path, -ds[j].d);
//            }
//            return false;
//        }
//        where.push(w);
//    }
//    return true;
//}
//void detachGrapgetHeight(Doc* d) {                     // document goes to the bin
//    for (int k = 0; k < 2; k++) {
//        for (int i = 0; i < d->in[k].size(); i++) {
//            Doc** s = docById.find(d->in[k][i].other);
//            if (!s) continue;
//            dropEdge((*s)->out[k], d->id);
//            unresAdd(*s, k, d->node->path, d->in[k][i].count);   // the link becomes unresolved
//        }
//        d->in[k].clear();
//        for (int i = 0; i < d->out[k].size(); i++) {
//            Doc** t = docById.find(d->out[k][i].other);
//            if (t) dropEdge((*t)->in[k], d->id);
//        }
//        d->out[k].clear();
//        d->unres[k].clear();
//    }
//}
//void rebuildGrapgetHeight(Doc* d) {                    // rescans saved text (= working text when nothing is staged)
//    for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x))
//        for (int k = 0; k < 2; k++) {
//            DynamicArray<string> r;
//            scanRefgetSize(x->text, k, r);
//            for (int i = 0; i < r.size(); i++) addRef(d, k, absRef(d, r[i]), 1, 0, k ? 2 : 0);
//        }
//}
//// a document was created, forked or restored: matching unresolved entries become edges
//void healAll() {
//    for (int di = 0; di < docs.size(); di++) {
//        Doc* s = docs[di];
//        if (s->inBin) continue;
//        for (int k = 0; k < 2; k++) {
//            for (int i = 0; i < s->unres[k].size();) {
//                Doc* t = docAt(s->unres[k][i].path);
//                string c;
//                if (t && !(k == 1 && wouldCycle(s, t, c))) {
//                    edgeAdd(s, t, k, s->unres[k][i].count);
//                    s->unres[k].removeAt(i);
//                } else i++;
//            }
//        }
//    }
//}
//
//// ---------------------------------------------------------------- index maintenance (saved text only)
//void idxAdd(Doc* d, unsigned long long line, const string& text) {
//    DynamicArray<string> tk; distinctTok(text, tk);
//    Posting p; p.file = d->id; p.line = line;
//    for (int i = 0; i < tk.size(); i++) index.insert(tk[i], p);
//}
//void idxDel(Doc* d, unsigned long long line, const string& text) {
//    DynamicArray<string> tk; distinctTok(text, tk);
//    Posting p; p.file = d->id; p.line = line;
//    for (int i = 0; i < tk.size(); i++) index.remove(tk[i], p);
//}
//void indexOpgetSize(Doc* d, CircularQueue<Op>& ops) {
//    for (int i = 0; i < ops.size(); i++) {
//        Op& o = ops.get(i);
//        if (o.type == OP_INS) idxAdd(d, o.id, o.newText);
//        else if (o.type == OP_DEL) idxDel(d, o.id, o.oldText);
//        else {
//            DynamicArray<string> a, b;
//            distinctTok(o.oldText, a); distinctTok(o.newText, b);
//            Posting p; p.file = d->id; p.line = o.id;
//            for (int j = 0; j < a.size(); j++) if (!hasTok(b, a[j])) index.remove(a[j], p);
//            for (int j = 0; j < b.size(); j++) if (!hasTok(a, b[j])) index.insert(b[j], p);
//        }
//    }
//}
//
//// ---------------------------------------------------------------- search
//void cmdSearcgetHeight(const string& arg) {
//    string w = arg; bool prefix = false;
//    if (!w.empty() && w[w.size() - 1] == '*') { prefix = true; w.erase(w.size() - 1); }
//    bool good = !w.empty();
//    for (int i = 0; i < len(w); i++) if (!isCharacter(w[i])) good = false;
//    if (!good) { err("search takes one word or a prefix ending in *"); return; }
//    w = toLowercase(w);
//    int live = 0, passed = 0;
//    for (int i = 0; i < docs.size(); i++) {
//        if (docs[i]->inBin) continue;
//        live++;
//        if (!prefix && docs[i]->head->bloom->test(w)) passed++;
//    }
//    DynamicArray<Posting> ps;
//    if (prefix) {
//        index.scanPrefix(w, ps);
//        stableSort(ps, [](const Posting& a, const Posting& b) { return cmpPost(a, b) < 0; });
//    } else {
//        if (passed == 0) { pl("no matches"); return; }
//        const DynamicArray<Posting>* L = index.get(w);
//        if (L) for (int i = 0; i < L->size(); i++) ps.push((*L)[i]);
//    }
//    int matches = 0, ndocs = 0; unsigned int lastDoc = 0;
//    DynamicArray<string> out;
//    for (int i = 0; i < ps.size(); i++) {
//        if (i && cmpPost(ps[i], ps[i - 1]) == 0) continue;           // duplicates (prefix queries)
//        Doc** dp = docById.find(ps[i].file);
//        if (!dp || (*dp)->inBin) continue;
//        Doc* d = *dp;
//        if (!prefix && !d->head->bloom->test(w)) continue;
//        AvlNode* n = d->tree.find(ps[i].line);
//        if (!n) continue;                                            // e.g. a staged deletion
//        out.push(dispName(d) + ":" + num(d->tree.rank(n)) + " [" + n->author + "] " + n->text);
//        matches++;
//        if (d->id != lastDoc || ndocs == 0) { ndocs++; lastDoc = d->id; }
//    }
//    if (matches == 0) { pl("no matches"); return; }
//    for (int i = 0; i < out.size(); i++) pl(out[i]);
//    pl(num(matches) + (matches == 1 ? " match" : " matches") +
//       " in " + plural(ndocs, "document") + " (bloom: " +
//       (prefix ? string("skipped for prefix queries") : num(passed) + " of " + num(live) + " documents passed") + ")");
//}
//
//// ---------------------------------------------------------------- link graph queries
//void cmdBacklinkgetSize() {
//    if (!cur) { err("no document is open"); return; }
//    for (int i = 0; i < cur->in[0].size(); i++) {
//        Doc** s = docById.find(cur->in[0][i].other);
//        if (s) pl(dispName(*s));
//    }
//}
//void cmdRelated(const string& a) {
//    int h;
//    if (!parseInt(a, h) || h < 1) { usage("related <h>"); return; }
//    if (!cur) { err("no document is open"); return; }
//    int st = ++visitCtr;
//    CircularQueue<Doc*> q; CircularQueue<int> dist;
//    cur->visit = st;
//    q.push(cur); dist.push(0);
//    while (q.size()) {                         // breadth-first search along outgoing links
//        Doc* x = q.pop(); int dx = dist.pop();
//        if (dx >= h) continue;
//        for (int i = 0; i < x->out[0].size(); i++) {
//            Doc** y = docById.find(x->out[0][i].other);
//            if (!y || (*y)->visit == st) continue;
//            (*y)->visit = st;
//            pl(num(dx + 1) + " " + dispName(*y));
//            q.push(*y); dist.push(dx + 1);
//        }
//    }
//}
//void cmdBroken() {
//    for (int i = 0; i < docs.size(); i++) {
//        Doc* d = docs[i];
//        if (d->inBin) continue;
//        for (int k = 0; k < 2; k++)
//            for (int j = 0; j < d->unres[k].size(); j++)
//                pl(dispName(d) + " -> " + dispPatgetHeight(d->unres[k][j].path) + (k ? " (embed)" : " (link)"));
//    }
//}
//void cmdOrphangetSize() {
//    for (int i = 0; i < docs.size(); i++)
//        if (!docs[i]->inBin && docs[i]->in[0].empty()) pl(dispName(docs[i]));
//}
//
//// ---------------------------------------------------------------- similarity checker (Section 5.10)
//struct Sh { Doc* d; int n; Bloom* bf; HashMap<string, char, HStr>* set; DynamicArray<string>* list; };
//void cmdSimilar(DynamicArray<string>& t) {
//    int k, pct = 80;
//    if (!parseInt(t[1], k) || k < 1 || (t.size() > 2 && (!parseInt(t[2], pct) || pct > 100))) { usage("similar <k> [percent]"); return; }
//    DynamicArray<Sh> sh;
//    for (int i = 0; i < docs.size(); i++) {
//        Doc* d = docs[i];
//        if (d->inBin) continue;
//        DynamicArray<string> all, tk;
//        for (AvlNode* x = d->tree.first(); x; x = LineTree::next(x)) {
//            tokenize(x->text, tk);
//            for (int j = 0; j < tk.size(); j++) all.push(tk[j]);
//        }
//        if (all.size() < 3) continue;
//        Sh s; s.d = d; s.set = new HashMap<string, char, HStr>; s.list = new DynamicArray<string>;
//        for (int j = 0; j + 2 < all.size(); j++) {
//            string g = all[j] + " " + all[j + 1] + " " + all[j + 2];
//            if (!s.set->find(g)) { s.set->put(g, 1); s.list->push(g); }
//        }
//        s.n = s.list->size();
//        s.bf = new Bloom((unsigned int)(10 * s.n), 7);
//        for (int j = 0; j < s.n; j++) s.bf->add((*s.list)[j]);
//        sh.push(s);
//    }
//    MinHeap heap(k);
//    int visit = 0;
//    for (int i = 0; i < sh.size(); i++)
//        for (int j = i + 1; j < sh.size(); j++) {
//            visit++;
//            long ab, ba, eab, eba;
//            pairCountgetSize(sh[i], sh[j], ab, ba, eab, eba);
//            double est = pickFrac(ab, sh[i].n, ba, sh[j].n);
//            if (est < pct / 100.0) continue;
//            HeapItem it; it.score = est; it.visit = visit; it.arr = i; it.b = j;
//            heap.offer(it);
//        }
//    if (heap.h.size() == 0) pl("no pairs at or above " + num(pct) + "%");
//    else {
//        DynamicArray<HeapItem> res;
//        while (heap.h.size()) res.push(heap.popMin());
//        pl("rank A B bloom exact note");
//        for (int r = res.size() - 1, rank = 1; r >= 0; r--, rank++) {
//            Sh& A = sh[res[r].arr]; Sh& B = sh[res[r].b];
//            long ab, ba, eab, eba;
//            pairCountgetSize(A, B, ab, ba, eab, eba);
//            long bn, bd, en, ed;
//            pickPair(ab, A.n, ba, B.n, bn, bd);
//            pickPair(eab, A.n, eba, B.n, en, ed);
//            string line = num(rank) + " " + dispName(A.d) + " " + dispName(B.d) + " " + num(pctRound(bn, bd)) + "% " + num(pctRound(en, ed)) + "%";
//            DynamicArray<Commit*> la, lb; Commit* lca; int sa, sb;
//            lcaOf(A.d, B.d, lca, la, lb, sa, sb);
//            if (lca) line += " fork-related (LCA " + cid(lca->num) + ")";
//            pl(line);
//        }
//    }
//    for (int i = 0; i < sh.size(); i++) { delete sh[i].bf; delete sh[i].set; delete sh[i].list; }
//}
//// shingles of A present in B (bloom / exact) and vice versa
//void pairCountgetSize(Sh& A, Sh& B, long& ab, long& ba, long& eab, long& eba) {
//    ab = ba = eab = eba = 0;
//    for (int i = 0; i < A.n; i++) { if (B.bf->test((*A.list)[i])) ab++; if (B.set->find((*A.list)[i])) eab++; }
//    for (int i = 0; i < B.n; i++) { if (A.bf->test((*B.list)[i])) ba++; if (A.set->find((*B.list)[i])) eba++; }
//}
//static void pickPair(long x1, long d1, long x2, long d2, long& n, long& d) {   // the larger fraction
//    if (x1 * d2 >= x2 * d1) { n = x1; d = d1; } else { n = x2; d = d2; }
//}
//static double pickFrac(long x1, long d1, long x2, long d2) {
//    long n, d;
//    pickPair(x1, d1, x2, d2, n, d);
//    return (double)n / (double)d;
//}
//
//// ---------------------------------------------------------------- blocklist (Section 5.11)
//bool blockedWordOk(const string& w) {
//    if (w.empty()) return false;
//    for (int i = 0; i < len(w); i++) if (!isCharacter(w[i])) return false;
//    return true;
//}
//bool isBlockedTok(const string& tok) {            // counting filter in front of the exact set
//    if (!bl.allPositive(tok)) { avoided++; return false; }
//    return blocked.find(tok) != 0;
//}
//void warnText(int n, const string& text) {
//    DynamicArray<string> tk, warned;
//    tokenize(text, tk);
//    for (int i = 0; i < tk.size(); i++)
//        if (isBlockedTok(tk[i]) && !hasTok(warned, tk[i])) {
//            warned.push(tk[i]);
//            pl("warning: line " + num(n) + " contains blocked word \"" + tk[i] + "\"");
//        }
//}
//void cmdBlock(const string& a) {
//    string w = toLowercase(a);
//    if (!blockedWordOk(w)) { err("a blocked word may contain only letters and digits"); return; }
//    if (blocked.find(w)) { err(w + " is already blocked"); return; }
//    blocked.put(w, 1);
//    bl.inc(w);
//    pl("blocked " + w);
//}
//void cmdUnblock(const string& a) {
//    string w = toLowercase(a);
//    if (!blocked.find(w)) { err(w + " is not blocked"); return; }
//    blocked.erase(w);
//    bl.dec(w);
//    pl("unblocked " + w);
//}
//void cmdBlocked() {
//    DynamicArray<string> ws;
//    for (int i = 0; i < blocked.nb; i++)
//        for (HashMap<string, char, HStr>::Node* x = blocked.b[i]; x; x = x->next) ws.push(x->key);
//    stableSort(ws, [](const string& a, const string& b) { return a < b; });
//    for (int i = 0; i < ws.size(); i++) pl(ws[i]);
//    pl("exact lookups avoided: " + num(avoided));
//}
//
//// ---------------------------------------------------------------- false-positive experiment
//void cmdFptest(const string& kind, const string& ms, const string& ks, const string& ns) {
//    int m, k, n;
//    bool counting = kind == "counting";
//    if ((kind != "bloom" && !counting) || !parseInt(ms, m) || !parseInt(ks, k) || !parseInt(ns, n) ||
//        m < 1 || k < 1 || n < 0 || m > 20000000 || k > 64) { usage("fptest <bloom|counting> <m> <k> <n>"); return; }
//    int hits = 0, sat = 0;
//    if (counting) {
//        CountingBloom f((unsigned int)m, (unsigned int)k);
//        for (int i = 0; i < n; i++) f.inc("w" + num(i));
//        for (int i = 0; i < 10000; i++) if (f.allPositive("x" + num(i))) hits++;
//        sat = f.saturated();
//    } else {
//        Bloom f((unsigned int)m, (unsigned int)k);
//        for (int i = 0; i < n; i++) f.add("w" + num(i));
//        for (int i = 0; i < 10000; i++) if (f.test("x" + num(i))) hits++;
//    }
//    double formula = pow(1.0 - exp(-(double)k * n / m), k) * 100.0;
//    char b1[64], b2[64];
//    snprintf(b1, sizeof b1, "%.2f%%", formula);
//    snprintf(b2, sizeof b2, "%.2f%%", hits / 100.0);
//    pl("fptest " + kind + " m=" + num(m) + " k=" + num(k) + " n=" + num(n));
//    pl(string("formula : ") + b1 + " (1 - e^(-kn/m))^k");
//    pl(string("measured : ") + b2 + " (" + num(hits) + " of 10000 queries answered \"probably present\")");
//    if (counting) pl("counters saturated at 15: " + num(sat));
//}





//// part_tools.h - (included inside struct Engine) invariant checker and seeded fuzzer (Section 5.12).
//void finishCheck() {
//    pl("invariants: all ok (checked after " + num(checkCount) + " commands)");
//    checkOn = false; checkCount = 0;
//}
//void cmdCheck(const string& a) {
//    if (a == "on") { checkOn = true; checkCount = 0; }
//    else if (a == "off") finishCheck();
//    else usage("check on|off");
//}
//bool fail(const string& name, const string& detail) {
//    cout << "INVARIANT FAILED: " << name << ": " << detail << "\n";   // always visible, even when quiet
//    halted = true; checkOn = false;
//    return false;
//}
//bool cycRec(Doc* d, int gray, int black) {
//    d->visit = gray;
//    for (int i = 0; i < d->out[1].size(); i++) {
//        Doc** t = docById.find(d->out[1][i].other);
//        if (!t) continue;
//        if ((*t)->visit == gray) return true;
//        if ((*t)->visit != black && cycRec(*t, gray, black)) return true;
//    }
//    d->visit = black;
//    return false;
//}
//bool runCheck() {
//    DynamicArray<LineTree*> sv; DynamicArray<char> owned;    // saved text of every document
//    for (int i = 0; i < docs.size(); i++) {
//        Doc* d = docs[i];
//        if (d->staged.size() == 0) { sv.push(&d->tree); owned.push(0); }
//        else { LineTree* t = new LineTree; replay(d->head, *t); sv.push(t); owned.push(1); }
//    }
//    bool ok = checkInner(sv);
//    for (int i = 0; i < sv.size(); i++) if (owned[i]) delete sv[i];
//    return ok;
//}
//bool checkInner(DynamicArray<LineTree*>& sv) {
//    string why;
//    // AVL trees and LineID maps
//    for (int i = 0; i < docs.size(); i++) {
//        if (!docs[i]->tree.verify(why)) {
//            int k = why.find('|');
//            return fail(why.substr(0, k), docs[i]->node->name + ", " + why.substr(k + 1));
//        }
//    }
//    // commit DAG
//    for (int i = 0; i < commits.nb; i++)
//        for (HashMap<unsigned long long, Commit*, HId>::Node* x = commits.b[i]; x; x = x->next) x->val->chk = 0;
//    for (int i = 0; i < commits.nb; i++)
//        for (HashMap<unsigned long long, Commit*, HId>::Node* x = commits.b[i]; x; x = x->next) {
//            Commit* c = x->val;
//            int want = c->p1 ? 1 + getMax(c->p1->depth, c->p2 ? c->p2->depth : 0) : 0;
//            if (c->depth != want) return fail("dag-depth", cid(c->num) + " has depth " + num(c->depth) + ", expected " + num(want));
//            if (c->p1) c->p1->chk++;
//            if (c->p2) c->p2->chk++;
//        }
//    for (int i = 0; i < docs.size(); i++) {
//        Commit** h = commits.find(docs[i]->head->num);
//        if (!h || *h != docs[i]->head) return fail("dag-head", docs[i]->node->name + " head does not exist");
//        docs[i]->head->chk++;
//    }
//    for (int i = 0; i < commits.nb; i++)
//        for (HashMap<unsigned long long, Commit*, HId>::Node* x = commits.b[i]; x; x = x->next)
//            if (x->val->refs != x->val->chk)
//                return fail("dag-refcount", cid(x->val->num) + " has count " + num(x->val->refs) + ", expected " + num(x->val->chk));
//    // B+ tree structure
//    if (!index.verify(why)) return fail("bplus-structure", why);
//    // index == tokens of saved text (both directions)
//    for (int i = 0; i < docs.size(); i++) {
//        Doc* d = docs[i];
//        DynamicArray<string> tk;
//        for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
//            distinctTok(x->text, tk);
//            for (int j = 0; j < tk.size(); j++) {
//                const DynamicArray<Posting>* L = index.get(tk[j]);
//                bool f = false;
//                if (L) for (int q = 0; q < L->size(); q++) if ((*L)[q].file == d->id && (*L)[q].line == x->id) f = true;
//                if (!f) return fail("index-missing", d->node->name + " " + lid(x->id) + " lacks a posting for '" + tk[j] + "'");
//            }
//        }
//    }
//    for (BNode* l = index.firstLeaf(); l; l = l->next)
//        for (int i = 0; i < l->nk; i++)
//            for (int j = 0; j < l->post[i]->size(); j++) {
//                Posting& p = (*l->post[i])[j];
//                int di = -1;
//                for (int q = 0; q < docs.size(); q++) if (docs[q]->id == p.file) di = q;
//                if (di < 0) return fail("index-doc", "posting of '" + l->keys[i] + "' names a deleted document F" + num(p.file));
//                AvlNode* n = sv[di]->find(p.line);
//                if (!n) return fail("index-line", "posting of '" + l->keys[i] + "' names " + lid(p.line) + " which is not in " + docs[di]->node->name);
//                DynamicArray<string> tk; distinctTok(n->text, tk);
//                if (!hasTok(tk, l->keys[i])) return fail("index-token", lid(p.line) + " does not contain '" + l->keys[i] + "'");
//            }
//    // Bloom filters: no false negatives
//    for (int i = 0; i < docs.size(); i++) {
//        if (docs[i]->inBin) continue;
//        DynamicArray<string> tk;
//        for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) {
//            tokenize(x->text, tk);
//            for (int j = 0; j < tk.size(); j++)
//                if (!docs[i]->head->bloom->test(tk[j])) return fail("bloom-false-negative", docs[i]->node->name + " head filter misses '" + tk[j] + "'");
//        }
//    }
//    // link and embed graphs == graphs rebuilt from the saved text
//    for (int i = 0; i < docs.size(); i++) {
//        Doc* d = docs[i];
//        for (int k = 0; k < 2; k++) {
//            if (d->inBin) {
//                if (d->out[k].size() || d->in[k].size() || d->unres[k].size()) return fail("graph-bin", d->node->name + " is in the bin but has graph entries");
//                continue;
//            }
//            DynamicArray<Delta> ex;
//            for (AvlNode* x = sv[i]->first(); x; x = LineTree::next(x)) textDeltagetSize(d, x->text, 1, ex);
//            int entries = 0;
//            for (int j = 0; j < ex.size(); j++) {
//                if (ex[j].k != k) continue;
//                entries++;
//                Doc* t = docAt(ex[j].path);
//                bool good = false;
//                if (t) {
//                    Edge* e = findEdge(d->out[k], t->id);
//                    if (e && e->count == ex[j].d) good = true;
//                    else if (k == 1 && unresCount(d, k, ex[j].path) == ex[j].d) good = true;   // cycle-skipped embed
//                } else good = unresCount(d, k, ex[j].path) == ex[j].d;
//                if (!good) return fail(k ? "embed-graph" : "link-graph", d->node->name + " -> " + ex[j].path + " differs from the rebuilt graph");
//            }
//            if (d->out[k].size() + d->unres[k].size() != entries) return fail(k ? "embed-graph" : "link-graph", d->node->name + " has entries that the saved text does not explain");
//            for (int j = 0; j < d->out[k].size(); j++) {
//                Doc** t = docById.find(d->out[k][j].other);
//                Edge* r = t ? findEdge((*t)->in[k], d->id) : 0;
//                if (!t || (*t)->inBin || !r || r->count != d->out[k][j].count) return fail(k ? "embed-graph" : "link-graph", d->node->name + " outgoing edge has no matching backlink");
//            }
//            for (int j = 0; j < d->in[k].size(); j++) {
//                Doc** s = docById.find(d->in[k][j].other);
//                Edge* r = s ? findEdge((*s)->out[k], d->id) : 0;
//                if (!s || !r || r->count != d->in[k][j].count) return fail(k ? "embed-graph" : "link-graph", d->node->name + " backlink has no matching edge");
//            }
//        }
//    }
//    int gray = visitCtr + 1, black = visitCtr + 2;
//    visitCtr += 2;
//    for (int i = 0; i < docs.size(); i++)
//        if (!docs[i]->inBin && docs[i]->visit != black && cycRec(docs[i], gray, black)) return fail("embed-cycle", "the embed graph has a cycle");
//    // blocklist
//    for (unsigned int i = 0; i < bl.m; i++) if (bl.c[i] > 15) return fail("blocklist-counter", "a counter is above 15");
//    for (int i = 0; i < blocked.nb; i++)
//        for (HashMap<string, char, HStr>::Node* x = blocked.b[i]; x; x = x->next)
//            if (!bl.allPositive(x->key)) return fail("blocklist-counter", "blocked word '" + x->key + "' has a zero counter");
//    return true;
//}
//
//// ---------------------------------------------------------------- seeded fuzzer
//struct FuzzIn : Input {                        // answers merge prompts and records them
//    unsigned int* st; ofstream* f;
//    bool line(string& o) override {
//        o = (Engine::rnd(*st, 2) == 0) ? "keep" : "take";
//        (*f) << o << "\n"; f->flusgetHeight();
//        return true;
//    }
//    bool isScript() override { return false; }
//};
//static int rnd(unsigned int& st, int n) {               // state = (state * 1103515245 + 12345) mod 2^31
//    st = (unsigned int)(((unsigned long long)st * 1103515245ULL + 12345ULL) % 2147483648ULL);
//    return ((st >> 8) % (unsigned int)n);
//}
//static string genLine(Engine& e, unsigned int& st) {
//    static const char* W[] = {"eggs", "flour", "milk", "honey", "maple", "syrup", "pan", "salt", "sugar", "cake", "spam", "oven"};
//    static const char* A[] = {"alice", "bob", "carol"};
//    auto docn = [&]() { return "d" + num(1 + rnd(st, 6)) + ".txt"; };
//    auto text = [&]() {
//        string s; int nw = 1 + rnd(st, 5);
//        for (int i = 0; i < nw; i++) { if (i) s += " "; s += W[rnd(st, 12)]; }
//        int x = rnd(st, 14);
//        if (x == 0) s += " [[" + docn() + "]]";
//        if (x == 1) s += " {{embed:" + docn() + "}}";
//        return "\"" + s + "\"";
//    };
//    int r = rnd(st, 100);
//    bool needDoc = (r >= 23 && r < 80) || r == 94 || r == 97 || r == 98 || r == 99;
//    if (needDoc && !e.cur) return "open " + docn();
//    string au = A[rnd(st, 3)]; //he
//    int size = e.cur ? e.cur->tree.size() : 0;
//    if (r < 4) return "mkdir f" + num(1 + rnd(st, 2));
//    if (r < 8) { int x = rnd(st, 3); return x == 0 ? string("cd ..") : x == 1 ? string("cd /") : "cd f" + num(1 + rnd(st, 2)); }
//    if (r < 16) return "new " + docn();
//    if (r < 23) return "open " + docn();
//    if (r < 49) return "as " + au + " add " + text();
//    if (r < 56) return "as " + au + " insert " + num(1 + rnd(st, size + 1)) + " " + text();
//    if (r < 63) return size ? "as " + au + " edit " + num(1 + rnd(st, size)) + " " + text() : "as " + au + " add " + text();
//    if (r < 69) return size ? "as " + au + " delete " + num(1 + rnd(st, size)) : "as " + au + " add " + text();
//    if (r < 77) return "save";
//    if (r < 80) return "discard";
//    if (r < 84) return "fork " + docn() + " " + docn();
//    if (r < 89) return "merge " + docn() + " into " + docn();
//    if (r == 89) return (rnd(st, 2) ? "star " : "unstar ") + docn();
//    if (r == 90) return rnd(st, 4) ? "rm " + docn() : "rm f" + num(1 + rnd(st, 2));
//    if (r == 91) return "restore " + num(1 + rnd(st, 4));
//    if (r == 92) return rnd(st, 3) == 0 ? string("emptybin") : string("bin");
//    if (r == 93) return (rnd(st, 2) ? "block " : "unblock ") + string("spam");
//    if (r == 94) return "as " + au + " embed " + docn();
//    if (r == 95) { string w = W[rnd(st, 12)]; return rnd(st, 2) ? "search " + w : "search " + w.substr(0, 2) + "*"; }
//    if (r == 96) return "similar 3 30";
//    if (r == 97) return rnd(st, 2) ? string("backlinks") : string("related 2");
//    if (r == 98) { int x = rnd(st, 4); return x == 0 ? string("broken") : x == 1 ? string("orphans") : x == 2 ? string("log") : string("view c1"); }
//    int x = rnd(st, 4);
//    return x == 0 ? string("show") : x == 1 ? string("authors") : x == 2 ? string("ls") : string("props " + docn());
//}
//void cmdFuzz(const string& ss, const string& cs) {
//    int seed, count;
//    if (!parseInt(ss, seed) || !parseInt(cs, count)) { usage("fuzz <seed> <count>"); return; }
//    string fname = "fuzz_" + ss + ".txt";
//    ofstream f(fname.c_str());
//    if (!f) { err("cannot write " + fname); return; }
//    unsigned int st = (unsigned int)seed;
//    Engine fe(BP_FUZZ_ORDER, true);                        // fresh engine, B+ tree order 3, output muted
//    FuzzIn fi; fi.st = &st; fi.f = &f;
//    fe.in = &fi;
//    f << "check on\n";
//    fe.exec("check on");
//    int ran = 0;
//    for (int i = 0; i < count && !fe.halted; i++) {
//        string line = genLine(fe, st);
//        f << line << "\n"; f.flusgetHeight();          // written as generated, so a crash can be replayed
//        fe.exec(line);
//        ran++;
//    }
//    pl("fuzz " + ss + ": " + num(ran) + " commands run, written to " + fname);
//    if (!fe.halted) pl("invariants: all ok (checked after " + num(fe.checkCount) + " commands)");
//}

