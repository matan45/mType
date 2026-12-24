import * from "Gui.mt";

class Gutter {
    // Per-line rendering with ItemSpacing.y forced to 0, so the gutter's
    // line height matches InputTextMultiline's (font_height with no extra
    // gap between rows). Without the spacing fix, gutter rows are taller
    // than editor rows and the gutter clips at ~10 visible numbers.
    public static function render(int lineCount): void {
        Gui::pushStyleVarY(GuiStyleVar::ITEM_SPACING, 0.0);
        int i = 1;
        while (i <= lineCount) {
            Gui::textColored(0.45, 0.50, 0.55, 1.0, "" + i);
            i = i + 1;
        }
        Gui::popStyleVar(1);
    }

    public static function widthFor(int lineCount): float {
        string sample = "" + lineCount + "0";
        float[] size = Gui::calcTextSize(sample);
        return size[0] + 8.0;
    }
}
