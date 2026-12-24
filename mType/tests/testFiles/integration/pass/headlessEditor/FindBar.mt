import * from "Gui.mt";
import * from "EditorState.mt";
import * from "EditorTab.mt";
import * from "FindReplace.mt";

class FindBar {
    // Render the find/replace toolbar. Mutates state.findText/replaceText/findStatus
    // and the active tab's buffer when Replace All is invoked.
    public static function render(EditorState state): void {
        if (Gui::beginChild("##findbar", -1.0, 64.0, true)) {
            Gui::text("Find:");
            Gui::sameLine();
            string newFind = Gui::inputText("##findInput", state.findText);
            state.findText = newFind;
            Gui::sameLine();
            if (Gui::button("Count")) {
                EditorTab tab = state.activeTab();
                int count = FindReplace::countMatches(tab.buffer, state.findText);
                state.findStatus = count + " match(es) for \"" + state.findText + "\"";
            }
            Gui::sameLine();
            if (Gui::button("Close")) {
                state.findVisible = false;
                state.findStatus = "";
            }

            Gui::text("Replace:");
            Gui::sameLine();
            string newReplace = Gui::inputText("##replaceInput", state.replaceText);
            state.replaceText = newReplace;
            Gui::sameLine();
            if (Gui::button("Replace All")) {
                EditorTab tab = state.activeTab();
                int count = FindReplace::countMatches(tab.buffer, state.findText);
                if (count == 0) {
                    state.findStatus = "no matches for \"" + state.findText + "\"";
                } else {
                    tab.buffer = FindReplace::replaceAll(tab.buffer, state.findText, state.replaceText);
                    tab.dirty = true;
                    tab.markBufferChanged();
                    state.findStatus = "replaced " + count + " match(es)";
                }
            }

            if (strLength(state.findStatus) > 0) {
                Gui::textColored(0.65, 0.85, 1.0, 1.0, state.findStatus);
            }
        }
        Gui::endChild();
    }
}
