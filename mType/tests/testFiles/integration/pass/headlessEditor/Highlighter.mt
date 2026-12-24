import * from "Gui.mt";
import * from "../../../lib/collections/ArrayList.mt";
import * from "Tokenizer.mt";

class Highlighter {
    public static function colorFor(int kind, int component): float {
        // Returns r/g/b for component 0/1/2 based on kind. Component 3 (alpha) is always 1.
        if (kind == TokenKind::KEYWORD) {
            if (component == 0) return 0.45;
            if (component == 1) return 0.65;
            if (component == 2) return 1.0;
        }
        if (kind == TokenKind::STRING) {
            if (component == 0) return 0.65;
            if (component == 1) return 0.85;
            if (component == 2) return 0.55;
        }
        if (kind == TokenKind::NUMBER) {
            if (component == 0) return 0.95;
            if (component == 1) return 0.70;
            if (component == 2) return 0.45;
        }
        if (kind == TokenKind::COMMENT) {
            if (component == 0) return 0.50;
            if (component == 1) return 0.55;
            if (component == 2) return 0.55;
        }
        if (kind == TokenKind::OPERATOR) {
            if (component == 0) return 0.85;
            if (component == 1) return 0.85;
            if (component == 2) return 0.40;
        }
        // IDENT, PUNCT, WHITESPACE: default near-white.
        if (component == 0) return 0.90;
        if (component == 1) return 0.90;
        return 0.92;
    }

    public static function renderLineTokens(ArrayList<Token> tokens): void {
        int n = tokens.size();
        if (n == 0) {
            Gui::text(" ");
            return;
        }
        for (int i = 0; i < n; i = i + 1) {
            Token t = tokens.get(i);
            float r = colorFor(t.kind, 0);
            float g = colorFor(t.kind, 1);
            float b = colorFor(t.kind, 2);
            Gui::textColored(r, g, b, 1.0, t.text);
            if (i < n - 1) {
                Gui::sameLine();
            }
        }
    }

    public static function renderCached(ArrayList<ArrayList<Token>> cachedLines): void {
        // Tight spacing: 0 horizontal gap between same-line tokens (so a
        // logical line hugs together rather than spanning twice the editor's
        // width), 0 vertical gap between lines (matches InputTextMultiline's
        // font_height-per-row layout).
        Gui::pushStyleVarVec2(GuiStyleVar::ITEM_SPACING, 0.0, 0.0);
        int n = cachedLines.size();
        for (int i = 0; i < n; i = i + 1) {
            renderLineTokens(cachedLines.get(i));
        }
        Gui::popStyleVar(1);
    }
}
