import * from "../../../lib/collections/ArrayList.mt";
import * from "LspTypes.mt";

class EditorTab {
    public string path;
    public string buffer;
    public bool dirty;

    // True when this.buffer was mutated externally (file load, find/replace)
    // and we still need to push it into the C++ TextEditor. Cleared once
    // the push has happened.
    public bool contentNeedsPush;

    // Line-count cache for the status bar. Token cache lives inside the
    // C++ TextEditor now, so we no longer maintain a per-line token list
    // here.
    public bool cacheValid;
    public int cachedLineCount;

    // LSP diagnostics for this tab, repopulated by EditorFrame from
    // LspClient.diagnosticsByUri whenever the active tab changes or a
    // publishDiagnostics notification arrives for this URI.
    public ArrayList<Diagnostic> diagnostics;

    public constructor(string path) {
        this.path = path;
        this.buffer = "";
        this.dirty = false;
        this.contentNeedsPush = true;
        this.cacheValid = false;
        this.cachedLineCount = 1;
        this.diagnostics = new ArrayList<Diagnostic>();
    }

    // Mutation came from outside the TextEditor widget (file load,
    // find/replace, etc.). Both invalidates the line-count cache AND
    // schedules a content push into the widget on the next render.
    public function markBufferChanged(): void {
        this.cacheValid = false;
        this.contentNeedsPush = true;
    }

    // Mutation came from inside the TextEditor widget (user typed). Only
    // invalidates the cache — pushing back would loop.
    public function markEditedFromWidget(): void {
        this.cacheValid = false;
    }

    public function rebuildCache(): void {
        int n = strLength(this.buffer);
        // Count newlines via indexOf (avoids the substring-loop bug we
        // tracked in MYT-287).
        int lineCount = 0;
        int searchFrom = 0;
        while (searchFrom < n) {
            string remaining = substring(this.buffer, searchFrom, n - searchFrom);
            int rel = indexOf(remaining, "\n");
            if (rel < 0) {
                searchFrom = n;
            } else {
                lineCount = lineCount + 1;
                searchFrom = searchFrom + rel + 1;
            }
        }
        this.cachedLineCount = lineCount + 1;
        this.cacheValid = true;
    }

    public function ensureCache(): void {
        if (!this.cacheValid) {
            this.rebuildCache();
        }
    }

    public function displayName(): string {
        int n = strLength(this.path);
        if (n == 0) return "untitled";
        int lastSlash = -1;
        int i = 0;
        while (i < n) {
            string c = substring(this.path, i, 1);
            if (c == "/" || c == "\\") {
                lastSlash = i;
            }
            i = i + 1;
        }
        if (lastSlash < 0) return this.path;
        return substring(this.path, lastSlash + 1, n - lastSlash - 1);
    }
}
