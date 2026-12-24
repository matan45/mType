import * from "Gui.mt";

class Theme {
    // Push count must match the number of pushStyleColor calls in push().
    public static final int COLOR_COUNT = 12;
    public static final int STYLE_VAR_COUNT = 3;

    public static function push(): void {
        Gui::pushStyleColor(GuiCol::WINDOW_BG,        0.117, 0.117, 0.117, 1.0);
        Gui::pushStyleColor(GuiCol::CHILD_BG,         0.145, 0.145, 0.149, 1.0);
        Gui::pushStyleColor(GuiCol::FRAME_BG,         0.180, 0.180, 0.180, 1.0);
        Gui::pushStyleColor(GuiCol::FRAME_BG_HOVERED, 0.220, 0.220, 0.220, 1.0);
        Gui::pushStyleColor(GuiCol::TEXT,             0.831, 0.831, 0.831, 1.0);
        Gui::pushStyleColor(GuiCol::BORDER,           0.235, 0.235, 0.235, 1.0);
        Gui::pushStyleColor(GuiCol::BUTTON,           0.235, 0.235, 0.235, 1.0);
        Gui::pushStyleColor(GuiCol::BUTTON_HOVERED,   0.300, 0.300, 0.300, 1.0);
        Gui::pushStyleColor(GuiCol::BUTTON_ACTIVE,    0.054, 0.388, 0.611, 1.0);
        Gui::pushStyleColor(GuiCol::HEADER,           0.054, 0.388, 0.611, 0.6);
        Gui::pushStyleColor(GuiCol::HEADER_HOVERED,   0.054, 0.388, 0.611, 0.8);
        Gui::pushStyleColor(GuiCol::HEADER_ACTIVE,    0.054, 0.388, 0.611, 1.0);

        Gui::pushStyleVarFloat(GuiStyleVar::FRAME_ROUNDING, 2.0);
        Gui::pushStyleVarFloat(GuiStyleVar::WINDOW_BORDER_SIZE, 0.0);
        Gui::pushStyleVarFloat(GuiStyleVar::CHILD_BORDER_SIZE, 1.0);
    }

    public static function pop(): void {
        Gui::popStyleColor(COLOR_COUNT);
        Gui::popStyleVar(STYLE_VAR_COUNT);
    }
}
