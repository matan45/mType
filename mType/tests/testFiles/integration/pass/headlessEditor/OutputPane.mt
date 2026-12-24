import * from "Gui.mt";
import * from "Os.mt";

class OutputPane {
    public static function render(float width, float height, bool hasRun, OsResult result): void {
        if (Gui::beginChild("##output", width, height, true)) {
            if (!hasRun) {
                Gui::textColored(0.55, 0.55, 0.55, 1.0, "Output will appear here after Run.");
            } else {
                if (result.success()) {
                    Gui::textColored(0.40, 0.85, 0.40, 1.0, "exit 0");
                } else {
                    Gui::textColored(1.00, 0.45, 0.45, 1.0, "exit " + result.exitCode);
                }

                if (strLength(result.stdout) > 0) {
                    Gui::separator();
                    Gui::textColored(0.70, 0.70, 0.70, 1.0, "stdout:");
                    Gui::text(result.stdout);
                }
                if (strLength(result.stderr) > 0) {
                    Gui::separator();
                    Gui::textColored(1.00, 0.45, 0.45, 1.0, "stderr:");
                    Gui::textColored(1.00, 0.65, 0.65, 1.0, result.stderr);
                }
            }
        }
        Gui::endChild();
    }
}
