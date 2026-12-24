import * from "Os.mt";
import * from "Fs.mt";

class Runner {
    private static function dirname(string path): string {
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
        if (lastSlash < 0) return ".";
        return substring(path, 0, lastSlash);
    }

    // Locate the mType interpreter to invoke. Prefers a sibling mType.exe
    // next to the running executable (so a built `CodeEditor.exe` doesn't
    // re-launch itself); falls back to the PATH-resolved name.
    public static function findMtypeExe(): string {
        string self = Os::thisExecutable();
        if (self == "") return "mType.exe";
        string dir = dirname(self);
        string candidate = Fs::pathJoin(dir, "mType.exe");
        if (Fs::exists(candidate)) return candidate;
        return "mType.exe";
    }

    public static function runScript(string filePath): OsResult {
        string exe = findMtypeExe();
        string[] args = new string[1];
        args[0] = filePath;
        return Os::run(exe, args);
    }
}
