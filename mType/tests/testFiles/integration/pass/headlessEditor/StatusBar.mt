import * from "Gui.mt";

class StatusBar {
    public static function render(string path, bool dirty, int lines, int chars,
                                  string lspState, string message): void {
        // VSCode-style blue strip at the bottom.
        Gui::pushStyleColor(GuiCol::CHILD_BG, 0.0, 0.478, 0.8, 1.0);
        Gui::pushStyleColor(GuiCol::TEXT,     1.0, 1.0, 1.0, 1.0);
        if (Gui::beginChild("##statusbar", -1.0, 24.0, false)) {
            string dirtyMark = "";
            if (dirty) {
                dirtyMark = "  *MODIFIED*";
            }
            string row = "  " + path + dirtyMark
                + "    Lines: " + lines
                + "    Chars: " + chars
                + "    " + lspState
                + "    UTF-8    mType";
            if (strLength(message) > 0) {
                row = row + "    | " + message;
            }
            Gui::text(row);
        }
        Gui::endChild();
        Gui::popStyleColor(2);
    }
}
