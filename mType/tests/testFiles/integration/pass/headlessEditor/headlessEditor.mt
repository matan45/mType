// MYT-738: a real program of 2700 lines, without a window. The JIT refused
// several loop shapes because this program went wrong when they were compiled.
//
// It is the code editor that was written in mType, examples/code-editor of
// commit 055e2388 (removed since), unchanged but for its imports. Its three
// libraries are replaced: Gui.mt (a scripted user, and a checksum of all that is
// drawn), Fs.mt (files in memory) and Os.mt (a scripted language server).
import * from "Gui.mt";
import * from "Fs.mt";
import * from "EditorFrame.mt";
import * from "Gutter.mt";
import * from "Highlighter.mt";
import * from "Tokenizer.mt";
import * from "../../../lib/collections/ArrayList.mt";

// The editor, and below it the shown text in the colours of its tokens.
class Session implements GuiFrame {
    private EditorFrame editor;

    public constructor(string path) {
        this.editor = new EditorFrame(path);
    }

    public function render(): void {
        this.editor.render();
        string rest = TextEditor::shownText();
        ArrayList<ArrayList<Token>> lines = new ArrayList<ArrayList<Token>>();
        int end = indexOf(rest, "\n");
        while (end >= 0) {
            lines.add(Tokenizer::tokenizeLine(substring(rest, 0, end)));
            rest = substring(rest, end + 1, strLength(rest) - end - 1);
            end = indexOf(rest, "\n");
        }
        lines.add(Tokenizer::tokenizeLine(rest));
        Gutter::render(lines.size());
        Highlighter::renderCached(lines);
    }

    public function shutdown(): void {
        this.editor.shutdown();
    }
}

Fs::put("C:\\w\\a.mt", "import * from \"b.mt\";\nclass A {\n    public int x;\n    public function get(): int { return this.x; }\n}\n");
Fs::put("C:\\w\\b.mt", "// comment\nint y = 42;\nstring s = \"t\\n\";\n");
Fs::put("C:\\w\\readme.md", "# hi\n");
Fs::put("C:\\w\\src\\m1.mt", "function f(): void {\n}\n\nf();\n");
Fs::put("C:\\w\\src\\m2.mt", "");
Fs::put("C:\\w\\lib\\z.mt", "print(1);\n");

Session session = new Session("C:\\w\\a.mt");
Gui::run(session, 100);
session.shutdown();
print("end " + Trace::calls + " " + Trace::checksum);
