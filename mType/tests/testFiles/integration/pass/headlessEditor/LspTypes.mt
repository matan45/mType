// Plain data classes mirroring the LSP wire shapes the editor consumes.
// Constructed by LspClient after parsing inbound JSON messages; consumed
// by DiagnosticsPanel, CompletionPopup, and the goto-def jump in EditorFrame.

class LspPosition {
    public int line;
    public int character;

    public constructor(int line, int character) {
        this.line = line;
        this.character = character;
    }
}

class LspRange {
    public LspPosition start;
    public LspPosition end;

    public constructor(LspPosition start, LspPosition end) {
        this.start = start;
        this.end = end;
    }
}

class Diagnostic {
    public LspRange range;
    public int severity;     // 1=Error, 2=Warning, 3=Info, 4=Hint; 0 if absent
    public string code;
    public string source;
    public string message;

    public constructor(LspRange range, int severity, string code, string source, string message) {
        this.range = range;
        this.severity = severity;
        this.code = code;
        this.source = source;
        this.message = message;
    }

    public function severityLabel(): string {
        if (this.severity == 1) return "E";
        if (this.severity == 2) return "W";
        if (this.severity == 3) return "I";
        if (this.severity == 4) return "H";
        return "?";
    }
}

class CompletionItem {
    public string label;
    public int kind;          // LSP CompletionItemKind enum value, 0 if absent
    public string detail;
    public string documentation;
    public string insertText;  // falls back to label if absent
    public string sortText;
    public string filterText;

    public constructor(string label, int kind, string detail, string documentation,
                       string insertText, string sortText, string filterText) {
        this.label = label;
        this.kind = kind;
        this.detail = detail;
        this.documentation = documentation;
        this.insertText = insertText;
        this.sortText = sortText;
        this.filterText = filterText;
    }

    // What actually gets typed into the buffer when the user picks this item.
    public function effectiveInsert(): string {
        if (strLength(this.insertText) > 0) return this.insertText;
        return this.label;
    }
}

class Location {
    public string uri;
    public LspRange range;

    public constructor(string uri, LspRange range) {
        this.uri = uri;
        this.range = range;
    }
}

// Returned by the server in response to textDocument/formatting; a single
// formatter response is a TextEdit[]. Applied to the buffer in reverse
// order so each edit doesn't shift the offsets of edits that come before it.
class TextEdit {
    public LspRange range;
    public string newText;

    public constructor(LspRange range, string newText) {
        this.range = range;
        this.newText = newText;
    }
}
