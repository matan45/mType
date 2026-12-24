// Pure-logic find/replace utilities. Headless-testable — no GUI deps.
class FindReplace {
    public static function findFrom(string buffer, string needle, int fromIndex): int {
        if (strLength(needle) == 0) return -1;
        int n = strLength(buffer);
        if (fromIndex < 0) {
            fromIndex = 0;
        }
        if (fromIndex >= n) return -1;
        string sub = substring(buffer, fromIndex, n - fromIndex);
        int rel = indexOf(sub, needle);
        if (rel < 0) return -1;
        return fromIndex + rel;
    }

    public static function countMatches(string buffer, string needle): int {
        if (strLength(needle) == 0) return 0;
        int count = 0;
        int i = 0;
        int n = strLength(buffer);
        int needleLen = strLength(needle);
        while (i <= n - needleLen) {
            string sub = substring(buffer, i, n - i);
            int idx = indexOf(sub, needle);
            if (idx < 0) break;
            count = count + 1;
            i = i + idx + needleLen;
        }
        return count;
    }

    public static function replaceAll(string buffer, string needle, string replacement): string {
        if (strLength(needle) == 0) return buffer;
        string result = "";
        int i = 0;
        int n = strLength(buffer);
        int needleLen = strLength(needle);
        while (i < n) {
            string sub = substring(buffer, i, n - i);
            int idx = indexOf(sub, needle);
            if (idx < 0) {
                result = result + sub;
                i = n;
            } else {
                result = result + substring(sub, 0, idx) + replacement;
                i = i + idx + needleLen;
            }
        }
        return result;
    }
}
