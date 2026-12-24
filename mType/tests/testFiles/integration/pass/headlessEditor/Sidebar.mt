import * from "Gui.mt";
import * from "Fs.mt";
import * from "EditorState.mt";

class Sidebar {
    private static function endsWith(string s, string suffix): bool {
        int sl = strLength(s);
        int el = strLength(suffix);
        if (el > sl) return false;
        return substring(s, sl - el, el) == suffix;
    }

    private static function basename(string path): string {
        int n = strLength(path);
        int lastSlash = -1;
        int i = 0;
        while (i < n) {
            string c = substring(path, i, 1);
            if (c == "/" || c == "\\") {
                lastSlash = i;
            }
            i = i + 1;
        }
        if (lastSlash < 0) return path;
        return substring(path, lastSlash + 1, n - lastSlash - 1);
    }

    private static function parentDir(string path): string {
        int n = strLength(path);
        if (n == 0) return path;
        int lastSlash = -1;
        int i = 0;
        while (i < n) {
            string c = substring(path, i, 1);
            if (c == "/" || c == "\\") {
                lastSlash = i;
            }
            i = i + 1;
        }
        if (lastSlash <= 0) return path;
        return substring(path, 0, lastSlash);
    }

    private static function isInterestingFile(string name): bool {
        return endsWith(name, ".mt") || endsWith(name, ".mtproj") || endsWith(name, ".md");
    }

    // Renders the file explorer with an editable path bar. Returns the path
    // of a file the user clicked (for the editor to open), or "" if no click.
    public static function render(float width, EditorState state, string activePath): string {
        string clicked = "";
        if (Gui::beginChild("##sidebar", width, -1.0, false)) {
            Gui::textColored(0.7, 0.7, 0.7, 1.0, "EXPLORER");
            Gui::separator();

            // Editable path. The InputText drives a draft string; we only
            // commit to sidebarDir when the draft resolves to a real dir,
            // otherwise listDir would throw on every keystroke.
            string newDraft = Gui::inputText("##sidebardir", state.sidebarDirDraft);
            state.sidebarDirDraft = newDraft;
            if (newDraft != state.sidebarDir && Fs::isDirectory(newDraft)) {
                state.sidebarDir = newDraft;
            }

            if (Gui::button("Up")) {
                string parent = parentDir(state.sidebarDir);
                if (Fs::isDirectory(parent)) {
                    state.sidebarDir = parent;
                    state.sidebarDirDraft = parent;
                }
            }
            Gui::sameLine();
            if (Gui::button("Reset")) {
                state.sidebarDir = Fs::currentDir();
                state.sidebarDirDraft = state.sidebarDir;
            }

            Gui::separator();

            if (!Fs::isDirectory(state.sidebarDir)) {
                Gui::textColored(0.85, 0.55, 0.55, 1.0, "(invalid path)");
            } else {
                string[] entries = Fs::listDir(state.sidebarDir);
                string activeBase = basename(activePath);

                // Directories first — clicking navigates in.
                for (int i = 0; i < entries.length; i = i + 1) {
                    string name = entries[i];
                    string fullPath = Fs::pathJoin(state.sidebarDir, name);
                    if (Fs::isDirectory(fullPath)) {
                        if (Gui::selectable("[+] " + name, false)) {
                            state.sidebarDir = fullPath;
                            state.sidebarDirDraft = fullPath;
                        }
                    }
                }

                // Then files.
                for (int j = 0; j < entries.length; j = j + 1) {
                    string name = entries[j];
                    string fullPath = Fs::pathJoin(state.sidebarDir, name);
                    if (!Fs::isDirectory(fullPath) && isInterestingFile(name)) {
                        bool isActive = name == activeBase;
                        if (Gui::selectable("    " + name, isActive)) {
                            clicked = fullPath;
                        }
                    }
                }
            }
        }
        Gui::endChild();
        return clicked;
    }
}
