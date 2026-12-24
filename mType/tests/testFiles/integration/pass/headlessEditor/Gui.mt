import * from "../../../lib/collections/HashMap.mt";
import * from "../../../lib/primitives/Float.mt";
import * from "../../../lib/primitives/Int.mt";
import * from "../../../lib/primitives/String.mt";

// The window library, without a window. What the editor draws goes into a
// checksum, and the user is a generator of numbers.

interface GuiFrame {
    public function render(): void;
}

// Every click, key and typed character comes from here, so each run of the
// program is the same session.
class Random {
    private static int seed = 12345;

    public static function next(int n): int {
        Random::seed = (Random::seed * 1103515245 + 12345) % 2147483648;
        return (Random::seed / 65536) % n;
    }
}

// A checksum of everything the editor draws.
class Trace {
    public static int checksum = 7;
    public static int calls = 0;

    public static function addText(string text): void {
        Trace::calls = Trace::calls + 1;
        int n = strLength(text);
        Trace::checksum = (Trace::checksum * 31 + n) % 1000003;
        if (n > 0) {
            string last = substring(text, n - 1, 1);
            Trace::checksum = (Trace::checksum + indexOf("abcdefghijklmnopqrstuvwxyz0123456789 ", last) + 3) % 1000003;
        }
    }

    public static function addNumber(float number): void {
        Trace::addText("" + number);
    }
}

class Gui {
    private static string selectedTab = "";

    public static function run(GuiFrame frame, int frames): void {
        for (int i = 1; i <= frames; i = i + 1) {
            frame.render();
            if (i % 10 == 0) {
                print("frame " + i + " calls " + Trace::calls + " checksum " + Trace::checksum);
            }
        }
    }

    public static function requestClose(): void {
        Trace::addText("close");
    }

    public static function begin(string name): bool {
        Trace::addText(name);
        return true;
    }

    public static function end(): void {
    }

    public static function beginFullscreen(string name): bool {
        return true;
    }

    public static function beginFloating(string name, float x, float y, float w, float h): bool {
        Trace::addNumber(x * 2.0 - y);
        return true;
    }

    public static function beginChild(string id, float width, float height, bool border): bool {
        Trace::addText(id);
        return true;
    }

    public static function endChild(): void {
    }

    public static function separator(): void {
    }

    public static function sameLine(): void {
    }

    public static function text(string value): void {
        Trace::addText(value);
    }

    public static function textColored(float r, float g, float b, float a, string text): void {
        Trace::addNumber(r + g * b);
        Trace::addText(text);
    }

    public static function calcTextSize(string text): float[] {
        float[] size = new float[2];
        size[0] = strLength(text) * 7.5;
        size[1] = 14.0;
        return size;
    }

    public static function pushStyleColor(int index, float r, float g, float b, float a): void {
        Trace::addNumber(r * a + g - b);
    }

    public static function popStyleColor(int count): void {
    }

    public static function pushStyleVarFloat(int index, float value): void {
        Trace::addNumber(value);
    }

    public static function pushStyleVarVec2(int index, float x, float y): void {
        Trace::addNumber(x + y);
    }

    public static function pushStyleVarY(int index, float y): void {
        Trace::addNumber(y);
    }

    public static function popStyleVar(int count): void {
    }

    public static function setGlobalFontScale(float scale): void {
        Trace::addNumber(scale);
    }

    public static function button(string label): bool {
        Trace::addText(label);
        return Random::next(60) == 0;
    }

    public static function checkbox(string label, bool value): bool {
        Trace::addText(label);
        if (Random::next(40) == 0) {
            return !value;
        }
        return value;
    }

    public static function selectable(string label, bool selected): bool {
        Trace::addText(label);
        return Random::next(150) == 0 || (selected && Random::next(300) == 0);
    }

    public static function inputText(string label, string value): string {
        if (Random::next(25) == 0) {
            return Random::next(2) == 0 ? "hello" : "C:\\w\\src";
        }
        if (Random::next(30) == 0) {
            return value + "e";
        }
        return value;
    }

    public static function beginTabBar(string id): bool {
        return true;
    }

    public static function endTabBar(): void {
    }

    // [the tab is selected, the tab stays open]
    public static function beginTabItem(string label, bool open): bool[] {
        Trace::addText(label);
        int start = indexOf(label, "###");
        string key = substring(label, start, strLength(label) - start);
        if (Gui::selectedTab == "" || Random::next(50) == 0) {
            Gui::selectedTab = key;
        }
        bool[] state = new bool[2];
        state[0] = Gui::selectedTab == key;
        state[1] = Random::next(400) != 0;
        if (!state[1]) {
            Gui::selectedTab = "";
        }
        return state;
    }

    public static function endTabItem(): void {
    }

    public static function isShortcutPressed(string spec): bool {
        return Random::next(spec == "escape" ? 30 : 45) == 0;
    }

    public static function ctrlClicked(): bool {
        return Random::next(80) == 0;
    }
}

class Document {
    public string text;
    public int position;

    public constructor() {
        this.text = "";
        this.position = 0;
    }
}

// The text widget: the user types, erases and moves the cursor.
class TextEditor {
    private static HashMap<String, Document> documents = new HashMap<String, Document>();
    private static string shownId = "";

    // The text that was drawn last.
    public static function shownText(): string {
        return TextEditor::document(TextEditor::shownId).text;
    }

    public static function setContent(string id, string content): void {
        Document d = TextEditor::document(id);
        d.text = content;
        if (d.position > strLength(content)) {
            d.position = strLength(content);
        }
    }

    public static function getContent(string id): string {
        return TextEditor::document(id).text;
    }

    public static function insertAtCursor(string id, string added): void {
        Document d = TextEditor::document(id);
        int n = strLength(d.text);
        d.text = substring(d.text, 0, d.position) + added + substring(d.text, d.position, n - d.position);
        d.position = d.position + strLength(added);
    }

    public static function eraseBeforeCursor(string id, int count): void {
        Document d = TextEditor::document(id);
        int erased = count > d.position ? d.position : count;
        int n = strLength(d.text);
        d.text = substring(d.text, 0, d.position - erased) + substring(d.text, d.position, n - d.position);
        d.position = d.position - erased;
    }

    public static function render(string id, float width, float height): void {
        TextEditor::shownId = id;
        int action = Random::next(10);
        Document d = TextEditor::document(id);
        int n = strLength(d.text);
        if (action < 4) {
            TextEditor::insertAtCursor(id, substring("abcdefghijklmnop_ (){};\n\"=", Random::next(26), 1));
        } else if (action == 4 && n > 0) {
            TextEditor::eraseBeforeCursor(id, 1 + Random::next(3));
        } else if (action == 5) {
            d.position = n == 0 ? 0 : Random::next(n + 1);
        }
        if (n > 700) {
            d.text = substring(d.text, 0, 300);
            if (d.position > 300) {
                d.position = 300;
            }
        }
    }

    public static function getCursorPosition(string id): int[] {
        Document d = TextEditor::document(id);
        int line = 0;
        int column = 0;
        for (int i = 0; i < d.position; i = i + 1) {
            if (substring(d.text, i, 1) == "\n") {
                line = line + 1;
                column = 0;
            } else {
                column = column + 1;
            }
        }
        int[] position = new int[2];
        position[0] = line;
        position[1] = column;
        return position;
    }

    public static function setCursorPosition(string id, int line, int column): void {
        Document d = TextEditor::document(id);
        int n = strLength(d.text);
        int i = 0;
        int l = 0;
        while (i < n && l < line) {
            if (substring(d.text, i, 1) == "\n") {
                l = l + 1;
            }
            i = i + 1;
        }
        int c = 0;
        while (i < n && c < column && substring(d.text, i, 1) != "\n") {
            i = i + 1;
            c = c + 1;
        }
        d.position = i;
    }

    public static function setViewAtLine(string id, int line): void {
        Trace::addNumber(line * 1.0);
    }

    public static function getCursorScreenPos(string id): float[] {
        int[] cursor = TextEditor::getCursorPosition(id);
        float[] position = new float[2];
        position[0] = cursor[1] * 7.5;
        position[1] = cursor[0] * 14.0;
        return position;
    }

    private static function document(string id): Document {
        String key = new String(id);
        if (!TextEditor::documents.containsKey(key)) {
            TextEditor::documents.put(key, new Document());
        }
        return TextEditor::documents.get(key);
    }
}

class GuiCol {
    public static final int TEXT = 0;
    public static final int WINDOW_BG = 2;
    public static final int CHILD_BG = 3;
    public static final int BORDER = 5;
    public static final int FRAME_BG = 7;
    public static final int FRAME_BG_HOVERED = 8;
    public static final int BUTTON = 21;
    public static final int BUTTON_HOVERED = 22;
    public static final int BUTTON_ACTIVE = 23;
    public static final int HEADER = 24;
    public static final int HEADER_HOVERED = 25;
    public static final int HEADER_ACTIVE = 26;
}

class GuiStyleVar {
    public static final int WINDOW_BORDER_SIZE = 4;
    public static final int CHILD_BORDER_SIZE = 8;
    public static final int FRAME_ROUNDING = 12;
    public static final int ITEM_SPACING = 14;
}
