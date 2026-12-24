import * from "Gui.mt";
import * from "../../../lib/collections/ArrayList.mt";
import * from "LspTypes.mt";

class DiagnosticsClick {
    public bool jumped;
    public int line;
    public int col;

    public constructor() {
        this.jumped = false;
        this.line = 0;
        this.col = 0;
    }
}

class DiagnosticsPanel {
    // Render the active tab's diagnostics. Returns a click result; if
    // jumped=true, the caller should move the editor cursor to (line, col)
    // and center the view.
    public static function render(float width, float height,
                                  ArrayList<Diagnostic> diags): DiagnosticsClick {
        DiagnosticsClick click = new DiagnosticsClick();
        if (Gui::beginChild("##diagnosticsPane", width, height, true)) {
            Gui::textColored(0.70, 0.70, 0.70, 1.0, "DIAGNOSTICS");
            Gui::separator();
            int n = diags.size();
            if (n == 0) {
                Gui::textColored(0.55, 0.55, 0.55, 1.0, "(no diagnostics)");
            } else {
                for (int i = 0; i < n; i = i + 1) {
                    Diagnostic d = diags.get(i);
                    string lineLabel = "" + (d.range.start.line + 1)
                        + ":" + (d.range.start.character + 1);
                    string row = d.severityLabel() + "  " + lineLabel
                        + "  " + d.message;
                    if (strLength(d.code) > 0) {
                        row = row + "  [" + d.code + "]";
                    }
                    // Color by severity for at-a-glance scanning.
                    DiagnosticsPanel::pushSeverityColor(d.severity);
                    bool clicked = Gui::selectable(row + "##diag" + i, false);
                    Gui::popStyleColor(1);
                    if (clicked) {
                        click.jumped = true;
                        click.line = d.range.start.line;
                        click.col = d.range.start.character;
                    }
                }
            }
        }
        Gui::endChild();
        return click;
    }

    private static function pushSeverityColor(int severity): void {
        if (severity == 1) {
            // Error: red.
            Gui::pushStyleColor(GuiCol::TEXT, 1.00, 0.50, 0.50, 1.00);
        } else if (severity == 2) {
            // Warning: yellow.
            Gui::pushStyleColor(GuiCol::TEXT, 0.95, 0.85, 0.40, 1.00);
        } else if (severity == 3) {
            // Info: blue.
            Gui::pushStyleColor(GuiCol::TEXT, 0.55, 0.75, 1.00, 1.00);
        } else {
            // Hint or unknown: dim gray.
            Gui::pushStyleColor(GuiCol::TEXT, 0.70, 0.70, 0.70, 1.00);
        }
    }
}
