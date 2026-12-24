import * from "Gui.mt";
import * from "Fs.mt";
import * from "Os.mt";
import * from "../../../lib/collections/ArrayList.mt";
import * from "../../../lib/primitives/String.mt";
import * from "EditorState.mt";
import * from "EditorTab.mt";
import * from "FindBar.mt";
import * from "OutputPane.mt";
import * from "Runner.mt";
import * from "Sidebar.mt";
import * from "StatusBar.mt";
import * from "Theme.mt";
import * from "LspTypes.mt";
import * from "LspClient.mt";
import * from "DiagnosticsPanel.mt";
import * from "CompletionPopup.mt";

class EditorFrame implements GuiFrame {
    private EditorState state;

    public constructor(string initialPath) {
        this.state = new EditorState(initialPath);
        this.tryLoadActive();
        this.startLsp();
        // Open the initial tab in the LSP after start so its first
        // didOpen carries the file's content.
        EditorTab tab = this.state.activeTab();
        if (strLength(tab.path) > 0) {
            this.state.lsp.didOpen(tab.path, tab.buffer);
        }
    }

    private function startLsp(): void {
        // The dev-tree layout puts the editor at bin/mType/<cfg>/<arch>/
        // and the language server at bin/mtype-language-server/<cfg>/<arch>/,
        // so they aren't siblings. A deployed drop may colocate them.
        // Try a few candidate paths and use the first that exists.
        string serverExe = this.findServerExe();
        if (strLength(serverExe) == 0) {
            this.state.statusMessage = "[lsp] mtype-language-server.exe not found";
            return;
        }
        this.state.lsp.start(serverExe, Fs::currentDir());
        if (this.state.lsp.failed) {
            this.state.statusMessage = "[lsp] " + this.state.lsp.failMessage;
        } else {
            this.state.statusMessage = "[lsp] " + serverExe;
        }
    }

    // Search known layout locations for the language-server exe. Returns
    // "" if none of the candidates resolve.
    private function findServerExe(): string {
        string selfExe = Os::thisExecutable();
        string selfDir = EditorFrame::parentDir(selfExe);

        string[] candidates = new string[6];
        // 1. Sibling in a deployed drop.
        candidates[0] = Fs::pathJoin(selfDir, "mtype-language-server.exe");
        // 2 & 3. Dev tree: from bin/mType/<cfg>/<arch>/, the server exe is
        // three levels up then back down into mtype-language-server/.
        string upBin = EditorFrame::parentDir(EditorFrame::parentDir(EditorFrame::parentDir(selfDir)));
        candidates[1] = Fs::pathJoin(upBin, "mtype-language-server\\Release\\x64\\mtype-language-server.exe");
        candidates[2] = Fs::pathJoin(upBin, "mtype-language-server\\Debug\\x64\\mtype-language-server.exe");
        // 4 & 5. Workspace-relative (when CWD is the repo root).
        string cwd = Fs::currentDir();
        candidates[3] = Fs::pathJoin(cwd, "bin\\mtype-language-server\\Release\\x64\\mtype-language-server.exe");
        candidates[4] = Fs::pathJoin(cwd, "bin\\mtype-language-server\\Debug\\x64\\mtype-language-server.exe");
        // 6. Last-resort: PATH lookup via the bare exe name.
        candidates[5] = "mtype-language-server.exe";

        for (int i = 0; i < candidates.length; i = i + 1) {
            if (Fs::exists(candidates[i])) {
                return candidates[i];
            }
        }
        return "";
    }

    public function shutdown(): void {
        this.state.lsp.shutdown();
    }

    private static function parentDir(string path): string {
        int n = strLength(path);
        if (n == 0) return path;
        int lastSlash = -1;
        int i = 0;
        while (i < n) {
            string c = substring(path, i, 1);
            if (c == "/" || c == "\\") {
                lastSlash = i;
            }
            i = i + 1;
        }
        if (lastSlash <= 0) return path;
        return substring(path, 0, lastSlash);
    }

    private function editorId(EditorTab tab): string {
        return "##editor:" + tab.path;
    }

    private function tryLoadActive(): void {
        EditorTab tab = this.state.activeTab();
        if (strLength(tab.path) > 0 && Fs::exists(tab.path)) {
            tab.buffer = Fs::readFile(tab.path);
            tab.dirty = false;
            this.state.statusMessage = "Loaded " + tab.path;
        } else {
            tab.buffer = "";
            tab.dirty = false;
            if (strLength(tab.path) == 0) {
                this.state.statusMessage = "untitled";
            } else {
                this.state.statusMessage = "New file: " + tab.path;
            }
        }
        tab.markBufferChanged();
    }

    private function save(): void {
        EditorTab tab = this.state.activeTab();
        if (strLength(tab.path) == 0) {
            this.state.statusMessage = "Cannot save: tab has no path";
            return;
        }
        Fs::writeFile(tab.path, tab.buffer);
        tab.dirty = false;
        this.state.statusMessage = "Saved " + tab.path;
        this.state.lsp.didSave(tab.path, tab.buffer);
    }

    private function openInTab(string path): void {
        int existing = this.state.findTabByPath(path);
        if (existing >= 0) {
            this.state.activeIndex = existing;
            return;
        }
        EditorTab newTab = new EditorTab(path);
        this.state.tabs.add(newTab);
        this.state.activeIndex = this.state.tabs.size() - 1;
        if (Fs::exists(path)) {
            newTab.buffer = Fs::readFile(path);
            this.state.statusMessage = "Loaded " + path;
        } else {
            this.state.statusMessage = "New file: " + path;
        }
        newTab.markBufferChanged();
        this.state.lsp.didOpen(path, newTab.buffer);
    }

    private function runScript(): void {
        EditorTab tab = this.state.activeTab();
        if (strLength(tab.path) == 0) {
            this.state.statusMessage = "Cannot run: tab has no path";
            return;
        }
        if (tab.dirty) {
            this.save();
        }
        this.state.lastRun = Runner::runScript(tab.path);
        this.state.hasRun = true;
        this.state.outputVisible = true;
        this.state.statusMessage = "Ran " + tab.path +
            " (exit " + this.state.lastRun.exitCode + ")";
    }

    private function suggestAtCursor(): void {
        EditorTab tab = this.state.activeTab();
        if (strLength(tab.path) == 0) return;
        if (!this.state.lsp.isReady()) return;
        int[] pos = TextEditor::getCursorPosition(this.editorId(tab));
        this.state.completionVisible = false;
        this.state.lsp.requestCompletion(tab.path, pos[0], pos[1]);
    }

    private function gotoDefAtCursor(): void {
        EditorTab tab = this.state.activeTab();
        if (strLength(tab.path) == 0) return;
        if (!this.state.lsp.isReady()) return;
        int[] pos = TextEditor::getCursorPosition(this.editorId(tab));
        this.state.lsp.requestDefinition(tab.path, pos[0], pos[1]);
    }

    private function formatActive(): void {
        EditorTab tab = this.state.activeTab();
        if (strLength(tab.path) == 0) return;
        if (!this.state.lsp.isReady()) return;
        this.state.lsp.requestFormat(tab.path);
        this.state.statusMessage = "Formatting " + tab.displayName() + "...";
    }

    // Process global hotkeys before any UI renders — these must fire even
    // when the TextEditor child window has keyboard focus, so the Shortcut
    // call uses ImGuiInputFlags_RouteGlobal in the C++ side.
    private function handleShortcuts(): void {
        if (Gui::isShortcutPressed("ctrl+s")) {
            this.save();
        }
        if (Gui::isShortcutPressed("ctrl+space")) {
            this.suggestAtCursor();
        }
        if (Gui::isShortcutPressed("alt+shift+f")) {
            this.formatActive();
        }
        // F12 is the keyboard equivalent of Ctrl+click for goto-def.
        // Reliable across the widget's mouse-event handling, which
        // interprets Ctrl+click as a multi-cursor gesture rather than a
        // plain caret move.
        if (Gui::isShortcutPressed("f12")) {
            this.gotoDefAtCursor();
        }
        // Escape always dismisses the completion popup, regardless of
        // which window currently has focus.
        if (this.state.completionVisible
            && Gui::isShortcutPressed("escape")) {
            this.state.completionVisible = false;
        }
    }

    // VSCode-style word at caret: identifier characters (alphanumeric or
    // underscore) immediately to the left of the cursor. Empty if the
    // caret is on whitespace or punctuation.
    private static function extractWordAtCursor(string buf, int line, int col): string {
        int offset = EditorFrame::lineColToOffset(buf, line, col);
        int start = offset;
        while (start > 0) {
            string c = substring(buf, start - 1, 1);
            if (!EditorFrame::isIdentChar(c)) break;
            start = start - 1;
        }
        return substring(buf, start, offset - start);
    }

    private static function isIdentChar(string c): bool {
        // mType doesn't allow >=/<= between strings; check membership in
        // an explicit character class instead.
        if (c == "_") return true;
        return indexOf("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789", c) >= 0;
    }

    // Auto-trigger / live-filter logic. Called every frame after the
    // buffer-diff has settled in renderTabBody.
    //   - Word transitions from empty to non-empty AND popup not visible
    //     -> fire fresh requestCompletion.
    //   - Popup is visible -> update completionWord (popup re-filters).
    //   - Word becomes empty while popup is visible -> dismiss.
    private function updateAutoCompletion(EditorTab tab): void {
        if (strLength(tab.path) == 0) {
            this.state.completionVisible = false;
            this.state.completionWord = "";
            this.state.lastWord = "";
            return;
        }
        int[] pos = TextEditor::getCursorPosition(this.editorId(tab));
        string word = EditorFrame::extractWordAtCursor(tab.buffer, pos[0], pos[1]);
        if (this.state.completionVisible) {
            this.state.completionWord = word;
            if (strLength(word) == 0) {
                this.state.completionVisible = false;
            }
        } else {
            // Trigger only when the user *starts* a new word, so we don't
            // flood the server with requests on every keystroke inside
            // an identifier they were already typing.
            if (strLength(this.state.lastWord) == 0 && strLength(word) >= 1
                && this.state.lsp.isReady()) {
                this.state.lsp.requestCompletion(tab.path, pos[0], pos[1]);
                this.state.completionWord = word;
            }
        }
        this.state.lastWord = word;
    }

    // Convert an LSP Position (line, character) on `buf` to a byte offset.
    // Treats one character as one byte — exact for ASCII source, and for
    // non-ASCII we accept minor drift since mType source is typically ASCII.
    private static function lineColToOffset(string buf, int line, int col): int {
        int n = strLength(buf);
        int offset = 0;
        int currentLine = 0;
        while (offset < n && currentLine < line) {
            if (substring(buf, offset, 1) == "\n") {
                currentLine = currentLine + 1;
            }
            offset = offset + 1;
        }
        int colCount = 0;
        while (offset < n && colCount < col) {
            string c = substring(buf, offset, 1);
            if (c == "\n") return offset;
            offset = offset + 1;
            colCount = colCount + 1;
        }
        return offset;
    }

    // Apply an LSP-formatter edit list to a buffer. Edits are non-overlapping
    // by spec; applying them in reverse order of start offset keeps earlier
    // offsets stable while later text gets rewritten.
    private static function applyTextEdits(string buf, ArrayList<TextEdit> edits): string {
        int n = edits.size();
        if (n == 0) return buf;
        // Precompute (startOff, endOff) on the original buffer.
        int[] starts = new int[n];
        int[] ends = new int[n];
        for (int i = 0; i < n; i = i + 1) {
            TextEdit e = edits.get(i);
            starts[i] = EditorFrame::lineColToOffset(buf, e.range.start.line, e.range.start.character);
            ends[i]   = EditorFrame::lineColToOffset(buf, e.range.end.line,   e.range.end.character);
        }
        // Sort indices by start offset descending (insertion sort — n is tiny).
        int[] order = new int[n];
        for (int i = 0; i < n; i = i + 1) order[i] = i;
        for (int i = 1; i < n; i = i + 1) {
            int cur = order[i];
            int j = i;
            while (j > 0 && starts[order[j - 1]] < starts[cur]) {
                order[j] = order[j - 1];
                j = j - 1;
            }
            order[j] = cur;
        }
        string result = buf;
        for (int i = 0; i < n; i = i + 1) {
            int idx = order[i];
            TextEdit e = edits.get(idx);
            int s = starts[idx];
            int t = ends[idx];
            int len = strLength(result);
            string before = substring(result, 0, s);
            string after = substring(result, t, len - t);
            result = before + e.newText + after;
        }
        return result;
    }

    // Pull diagnostics for the active tab from the LSP client into the
    // tab's diagnostics field. Called each frame; cheap (a HashMap lookup
    // and a reference assignment).
    private function syncActiveDiagnostics(): void {
        EditorTab tab = this.state.activeTab();
        String uri = new String(LspClient::pathToUri(tab.path));
        if (this.state.lsp.diagnosticsByUri.containsKey(uri)) {
            tab.diagnostics = this.state.lsp.diagnosticsByUri.get(uri);
        }
    }

    // Drain any LSP responses that have arrived since the last frame and
    // turn them into UI state changes (popup visible, cursor jump,
    // formatter rewrite).
    private function consumeLspResponses(): void {
        EditorTab tab = this.state.activeTab();
        if (this.state.lsp.completionReady) {
            this.state.completionItems = this.state.lsp.completionResult;
            this.state.completionVisible = true;
            this.state.lsp.completionReady = false;
        }
        if (this.state.lsp.definitionReady) {
            Location? loc = this.state.lsp.definitionResult;
            this.state.lsp.definitionReady = false;
            if (loc != null) {
                string targetPath = LspClient::uriToPath(loc.uri);
                if (targetPath != tab.path) {
                    this.openInTab(targetPath);
                }
                EditorTab dest = this.state.activeTab();
                string id = this.editorId(dest);
                TextEditor::setCursorPosition(id, loc.range.start.line, loc.range.start.character);
                TextEditor::setViewAtLine(id, loc.range.start.line);
            }
        }
        if (this.state.lsp.formatReady) {
            this.state.lsp.formatReady = false;
            ArrayList<TextEdit> edits = this.state.lsp.formatResult;
            if (edits.size() == 0) {
                this.state.statusMessage = "Format: no changes";
            } else {
                string newBuf = EditorFrame::applyTextEdits(tab.buffer, edits);
                if (newBuf != tab.buffer) {
                    tab.buffer = newBuf;
                    tab.dirty = true;
                    // Push back into the widget; the next renderTabBody
                    // diff would otherwise immediately undo the rewrite by
                    // syncing the widget's stale content over our buffer.
                    tab.markBufferChanged();
                    if (strLength(tab.path) > 0) {
                        this.state.lsp.didChange(tab.path, tab.buffer);
                    }
                    this.state.statusMessage = "Formatted " + tab.displayName();
                } else {
                    this.state.statusMessage = "Format: no changes";
                }
            }
        }
    }

    private function renderToolbar(): void {
        if (Gui::button("Open")) {
            this.tryLoadActive();
        }
        Gui::sameLine();
        if (Gui::button("Save")) {
            this.save();
        }
        Gui::sameLine();
        if (Gui::button("Run")) {
            this.runScript();
        }
        Gui::sameLine();
        if (Gui::button("Find")) {
            this.state.findVisible = !this.state.findVisible;
        }
        Gui::sameLine();
        if (Gui::button("Suggest")) {
            this.suggestAtCursor();
        }
        Gui::sameLine();
        if (Gui::button("Goto Def")) {
            this.gotoDefAtCursor();
        }
        Gui::sameLine();
        if (Gui::button("Close")) {
            Gui::requestClose();
        }
        Gui::sameLine();
        this.state.sidebarVisible = Gui::checkbox("Sidebar", this.state.sidebarVisible);
        Gui::sameLine();
        this.state.outputVisible = Gui::checkbox("Output", this.state.outputVisible);
        Gui::sameLine();
        this.state.diagnosticsVisible = Gui::checkbox("Diagnostics", this.state.diagnosticsVisible);

        Gui::sameLine();
        if (Gui::button("A-")) {
            this.state.fontScale = this.state.fontScale - 0.1;
            if (this.state.fontScale < 0.6) {
                this.state.fontScale = 0.6;
            }
        }
        Gui::sameLine();
        if (Gui::button("A+")) {
            this.state.fontScale = this.state.fontScale + 0.1;
            if (this.state.fontScale > 3.0) {
                this.state.fontScale = 3.0;
            }
        }
    }

    // Renders one tab's body using the C++ TextEditor (ImGuiColorTextEdit).
    // mType keeps tab.buffer as the source of truth across operations
    // (save/run/find), so we sync content in/out around the widget call.
    private function renderTabBody(EditorTab tab): void {
        string id = this.editorId(tab);
        if (tab.contentNeedsPush) {
            TextEditor::setContent(id, tab.buffer);
            tab.contentNeedsPush = false;
        }
        TextEditor::render(id, -1.0, -1.0);
        // Ctrl+left-click is treated as goto-def: the widget has already
        // moved the caret to the click point, so reading the cursor
        // position gives the LSP the spot the user clicked on.
        if (Gui::ctrlClicked() && strLength(tab.path) > 0
            && this.state.lsp.isReady()) {
            int[] pos = TextEditor::getCursorPosition(id);
            this.state.lsp.requestDefinition(tab.path, pos[0], pos[1]);
        }
        string newContent = TextEditor::getContent(id);
        if (newContent != tab.buffer) {
            tab.buffer = newContent;
            tab.dirty = true;
            tab.markEditedFromWidget();
            // Untitled tabs have no URI for the server to associate
            // diagnostics with, so skip didChange — the user gets no
            // language intelligence until they save under a path.
            if (strLength(tab.path) > 0) {
                this.state.lsp.didChange(tab.path, tab.buffer);
            }
        }
        // VSCode-style auto-trigger and live filter. Runs every frame
        // (not just on diff) so cursor moves via arrow keys / clicks
        // immediately update or dismiss the popup, not just typing.
        this.updateAutoCompletion(tab);
    }

    private function renderTabsAndBody(): void {
        // Reserve room for whichever bottom panels are visible. The
        // completion popup is now a floating window anchored at the caret
        // so it doesn't claim layout space here.
        float topRowHeight = -1.0;
        float reserved = 0.0;
        if (this.state.diagnosticsVisible) reserved = reserved + 140.0;
        if (this.state.outputVisible) reserved = reserved + 200.0;
        if (reserved > 0.0) topRowHeight = -reserved;

        int closeIndex = -1;

        if (Gui::beginChild("##editorTopRow", -1.0, topRowHeight, false)) {
            if (Gui::beginTabBar("##tabs")) {
                for (int i = 0; i < this.state.tabs.size(); i = i + 1) {
                    EditorTab tab = this.state.tabs.get(i);
                    string label = tab.displayName();
                    if (tab.dirty) {
                        label = label + " *";
                    }
                    label = label + "###tab:" + tab.path;
                    bool[] result = Gui::beginTabItem(label, true);
                    bool selected = result[0];
                    bool stillOpen = result[1];
                    if (!stillOpen) {
                        closeIndex = i;
                    }
                    if (selected) {
                        this.state.activeIndex = i;
                        this.renderTabBody(tab);
                        Gui::endTabItem();
                    }
                }
                Gui::endTabBar();
            }
        }
        Gui::endChild();

        if (closeIndex >= 0) {
            this.state.closeTab(closeIndex);
        }
    }

    private function renderEditorPane(): void {
        this.renderToolbar();
        Gui::separator();
        if (this.state.findVisible) {
            FindBar::render(this.state);
        }
        this.renderTabsAndBody();

        if (this.state.diagnosticsVisible) {
            EditorTab tab = this.state.activeTab();
            DiagnosticsClick click = DiagnosticsPanel::render(-1.0, 140.0, tab.diagnostics);
            if (click.jumped) {
                string id = this.editorId(tab);
                TextEditor::setCursorPosition(id, click.line, click.col);
                TextEditor::setViewAtLine(id, click.line);
            }
        }

        if (this.state.outputVisible) {
            OutputPane::render(-1.0, -1.0, this.state.hasRun, this.state.lastRun);
        }
    }

    public function render(): void {
        Gui::setGlobalFontScale(this.state.fontScale);
        Theme::push();

        // Drain LSP traffic before any UI rendering. Bytes come in via the
        // child's stdout pipe; pump() turns complete frames into state
        // updates (diagnostics, completion responses, definition jumps).
        this.state.lsp.pump();
        this.consumeLspResponses();
        this.syncActiveDiagnostics();
        this.handleShortcuts();

        if (Gui::beginFullscreen("##MainEditor")) {
            // -28 reserves height for the bottom status bar.
            if (Gui::beginChild("##topRow", -1.0, -28.0, false)) {
                if (this.state.sidebarVisible) {
                    string clicked = Sidebar::render(280.0, this.state,
                                                     this.state.activeTab().path);
                    if (clicked != "") {
                        this.openInTab(clicked);
                    }
                    Gui::sameLine();
                }
                if (Gui::beginChild("##editorPane", -1.0, -1.0, false)) {
                    this.renderEditorPane();
                }
                Gui::endChild();
            }
            Gui::endChild();

            EditorTab activeTab = this.state.activeTab();
            activeTab.ensureCache();
            int chars = strLength(activeTab.buffer);
            string lspState = "LSP: off";
            if (this.state.lsp.failed) {
                lspState = "LSP: failed";
            } else if (this.state.lsp.isReady()) {
                lspState = "LSP: ready";
            } else if (this.state.lsp.procId != 0) {
                lspState = "LSP: starting";
            }
            StatusBar::render(activeTab.path, activeTab.dirty,
                              activeTab.cachedLineCount, chars,
                              lspState, this.state.statusMessage);
        }
        Gui::end();

        // Floating completion dropdown, anchored at the caret. Drawn
        // AFTER the main fullscreen window so it stacks above everything.
        // Escape (handled in handleShortcuts) and the popup's X button
        // both dismiss without picking.
        if (this.state.completionVisible) {
            EditorTab activeForPopup = this.state.activeTab();
            string id = this.editorId(activeForPopup);
            float[] pos = TextEditor::getCursorScreenPos(id);
            if (Gui::beginFloating("##completionDropdown", pos[0], pos[1], 0.0, 0.0)) {
                CompletionPick pick = CompletionPopup::render(
                    this.state.completionItems, this.state.completionWord);
                if (pick.picked) {
                    // Replace the partially-typed word with the chosen
                    // suggestion. Otherwise typing "fo" and picking "foo"
                    // yields "fofoo".
                    int n = strLength(this.state.completionWord);
                    if (n > 0) {
                        TextEditor::eraseBeforeCursor(id, n);
                    }
                    TextEditor::insertAtCursor(id, pick.insertText);
                    this.state.completionVisible = false;
                    this.state.completionWord = "";
                    this.state.lastWord = "";
                }
                if (pick.dismissed) {
                    this.state.completionVisible = false;
                    this.state.completionWord = "";
                }
            }
            Gui::end();
        }

        Theme::pop();
    }
}
