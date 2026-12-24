import * from "../../../lib/collections/HashMap.mt";
import * from "../../../lib/primitives/String.mt";

// The file system, in memory.
class Fs {
    private static HashMap<String, String> files = new HashMap<String, String>();

    public static function put(string path, string content): void {
        Fs::files.put(new String(path), new String(content));
    }

    public static function readFile(string path): string {
        return Fs::files.get(new String(path)).getValue();
    }

    public static function writeFile(string path, string content): void {
        Fs::put(path, content);
    }

    public static function exists(string path): bool {
        return Fs::files.containsKey(new String(path)) || indexOf(path, "bin\\mtype-language-server\\Release") >= 0;
    }

    public static function isDirectory(string path): bool {
        return path == "C:\\w" || path == "C:\\w\\src" || path == "C:\\w\\lib";
    }

    public static function listDir(string path): string[] {
        if (path == "C:\\w") {
            return ["src", "lib", "readme.md", "a.mt", "b.mt", "x.bin"];
        }
        if (path == "C:\\w\\src") {
            return ["m1.mt", "m2.mt", "note.txt"];
        }
        return ["z.mt"];
    }

    public static function currentDir(): string {
        return "C:\\w";
    }

    public static function pathJoin(string a, string b): string {
        return a + "\\" + b;
    }
}
