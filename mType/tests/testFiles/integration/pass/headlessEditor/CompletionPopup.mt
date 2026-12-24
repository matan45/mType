import * from "Gui.mt";
import * from "../../../lib/collections/ArrayList.mt";
import * from "LspTypes.mt";

// Returned from CompletionPopup.render so the caller can apply the
// selection (insert at cursor + dismiss + send a fresh didChange).
class CompletionPick {
    public bool picked;
    public bool dismissed;
    public string insertText;

    public constructor() {
        this.picked = false;
        this.dismissed = false;
        this.insertText = "";
    }
}

class CompletionPopup {
    // Render the popup body. The caller wraps this in a floating window
    // anchored at the caret. Picking an item sets pick.picked; clicking
    // the close button sets pick.dismissed. `filterPrefix` narrows the
    // visible list to items whose label starts with that prefix
    // (case-insensitive) — empty string shows all items.
    public static function render(ArrayList<CompletionItem> items,
                                  string filterPrefix): CompletionPick {
        CompletionPick out = new CompletionPick();
        if (Gui::beginChild("##completionPopup", 360.0, 220.0, false)) {
            string heading = "COMPLETIONS";
            if (strLength(filterPrefix) > 0) {
                heading = "COMPLETIONS  '" + filterPrefix + "'";
            }
            Gui::textColored(0.70, 0.70, 0.70, 1.0, heading);
            Gui::sameLine();
            Gui::pushStyleColor(GuiCol::BUTTON, 0.30, 0.10, 0.10, 1.0);
            if (Gui::button("X##complClose")) {
                out.dismissed = true;
            }
            Gui::popStyleColor(1);
            Gui::separator();

            int total = items.size();
            string lower = CompletionPopup::toLower(filterPrefix);
            int matched = 0;
            int shownCap = 50;
            // Two-pass match: prefer prefix matches; fall back to
            // case-insensitive substring matches if no prefix matches
            // exist. Helps when the user typo'd an early character
            // (e.g. "gret" still surfaces "greet").
            bool anyPrefix = false;
            for (int i = 0; i < total; i = i + 1) {
                if (CompletionPopup::startsWithCI(items.get(i).label, lower)) {
                    anyPrefix = true;
                    break;
                }
            }
            for (int i = 0; i < total; i = i + 1) {
                CompletionItem it = items.get(i);
                bool keep = false;
                if (strLength(lower) == 0) {
                    keep = true;
                } else if (anyPrefix) {
                    keep = CompletionPopup::startsWithCI(it.label, lower);
                } else {
                    keep = CompletionPopup::containsCI(it.label, lower);
                }
                if (!keep) continue;
                if (matched >= shownCap) {
                    matched = matched + 1;
                    continue;
                }
                string row = it.label;
                if (strLength(it.detail) > 0) {
                    row = row + "    " + it.detail;
                }
                if (Gui::selectable(row + "##compl" + i, false)) {
                    out.picked = true;
                    out.insertText = it.effectiveInsert();
                }
                matched = matched + 1;
            }
            if (matched == 0) {
                if (total == 0) {
                    Gui::textColored(0.55, 0.55, 0.55, 1.0,
                        "(server returned 0 items)");
                } else {
                    Gui::textColored(0.55, 0.55, 0.55, 1.0,
                        "(no matches in " + total + " items)");
                }
            } else if (matched > shownCap) {
                Gui::textColored(0.55, 0.55, 0.55, 1.0,
                    "(" + (matched - shownCap) + " more)");
            }
        }
        Gui::endChild();
        return out;
    }

    private static function toLower(string s): string {
        // Local lowercase that doesn't care about non-ASCII; LSP labels
        // are virtually always ASCII identifiers. mType disallows >=/<=
        // between strings, so membership is via indexOf.
        int n = strLength(s);
        string out = "";
        int i = 0;
        while (i < n) {
            string c = substring(s, i, 1);
            if (indexOf("ABCDEFGHIJKLMNOPQRSTUVWXYZ", c) >= 0) {
                out = out + CompletionPopup::asciiToLower(c);
            } else {
                out = out + c;
            }
            i = i + 1;
        }
        return out;
    }

    private static function asciiToLower(string upperChar): string {
        if (upperChar == "A") return "a";  if (upperChar == "B") return "b";
        if (upperChar == "C") return "c";  if (upperChar == "D") return "d";
        if (upperChar == "E") return "e";  if (upperChar == "F") return "f";
        if (upperChar == "G") return "g";  if (upperChar == "H") return "h";
        if (upperChar == "I") return "i";  if (upperChar == "J") return "j";
        if (upperChar == "K") return "k";  if (upperChar == "L") return "l";
        if (upperChar == "M") return "m";  if (upperChar == "N") return "n";
        if (upperChar == "O") return "o";  if (upperChar == "P") return "p";
        if (upperChar == "Q") return "q";  if (upperChar == "R") return "r";
        if (upperChar == "S") return "s";  if (upperChar == "T") return "t";
        if (upperChar == "U") return "u";  if (upperChar == "V") return "v";
        if (upperChar == "W") return "w";  if (upperChar == "X") return "x";
        if (upperChar == "Y") return "y";  if (upperChar == "Z") return "z";
        return upperChar;
    }

    private static function startsWithCI(string label, string lowerPrefix): bool {
        int pn = strLength(lowerPrefix);
        if (pn == 0) return true;
        if (strLength(label) < pn) return false;
        string head = CompletionPopup::toLower(substring(label, 0, pn));
        return head == lowerPrefix;
    }

    private static function containsCI(string label, string lowerNeedle): bool {
        if (strLength(lowerNeedle) == 0) return true;
        return indexOf(CompletionPopup::toLower(label), lowerNeedle) >= 0;
    }
}
