import * from "Fs.mt";
import * from "Os.mt";
import * from "../../../lib/collections/ArrayList.mt";
import * from "EditorTab.mt";
import * from "LspClient.mt";
import * from "LspTypes.mt";

class EditorState {
    // UI-wide state.
    public string statusMessage;
    public bool sidebarVisible;
    public string sidebarDir;
    public string sidebarDirDraft;
    public float fontScale;
    public bool outputVisible;
    public bool hasRun;
    public OsResult lastRun;

    // Tabs.
    public ArrayList<EditorTab> tabs;
    public int activeIndex;

    // Find / replace state.
    public bool findVisible;
    public string findText;
    public string replaceText;
    public string findStatus;

    // LSP integration. Diagnostics panel + completion popup live here so
    // EditorFrame and the panel renderers share the same instances.
    public LspClient lsp;
    public bool diagnosticsVisible;
    public bool completionVisible;
    public ArrayList<CompletionItem> completionItems;
    // VSCode-style live-filter state. completionWord is the identifier
    // prefix at the caret used to narrow the displayed items; lastWord
    // is the previous frame's word, used to detect the empty→non-empty
    // transition that auto-triggers a fresh completion request.
    public string completionWord;
    public string lastWord;

    public constructor(string initialPath) {
        this.statusMessage = "";
        this.sidebarVisible = true;
        this.sidebarDir = Fs::currentDir();
        this.sidebarDirDraft = this.sidebarDir;
        this.fontScale = 1.0;
        this.outputVisible = false;
        this.hasRun = false;
        this.lastRun = new OsResult(0, "", "");

        this.tabs = new ArrayList<EditorTab>();
        this.tabs.add(new EditorTab(initialPath));
        this.activeIndex = 0;

        this.findVisible = false;
        this.findText = "";
        this.replaceText = "";
        this.findStatus = "";

        this.lsp = new LspClient();
        this.diagnosticsVisible = false;
        this.completionVisible = false;
        this.completionItems = new ArrayList<CompletionItem>();
        this.completionWord = "";
        this.lastWord = "";
    }

    public function activeTab(): EditorTab {
        if (this.tabs.size() == 0) {
            // Recover by appending an empty untitled tab.
            this.tabs.add(new EditorTab(""));
            this.activeIndex = 0;
        }
        if (this.activeIndex < 0 || this.activeIndex >= this.tabs.size()) {
            this.activeIndex = 0;
        }
        return this.tabs.get(this.activeIndex);
    }

    // Returns the index of an existing tab with the same path, or -1.
    public function findTabByPath(string path): int {
        for (int i = 0; i < this.tabs.size(); i = i + 1) {
            if (this.tabs.get(i).path == path) {
                return i;
            }
        }
        return -1;
    }

    public function closeTab(int index): void {
        if (index < 0 || index >= this.tabs.size()) return;
        this.tabs.removeAt(index);
        if (this.tabs.size() == 0) {
            this.tabs.add(new EditorTab(""));
            this.activeIndex = 0;
            return;
        }
        if (this.activeIndex >= this.tabs.size()) {
            this.activeIndex = this.tabs.size() - 1;
        }
    }
}
