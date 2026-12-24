import * from "Gui.mt";

class OsResult {
    public int exitCode;
    public string stdout;
    public string stderr;

    public constructor(int exitCode, string stdout, string stderr) {
        this.exitCode = exitCode;
        this.stdout = stdout;
        this.stderr = stderr;
    }

    public function success(): bool {
        return this.exitCode == 0;
    }
}

// Processes. The one that is spawned is a scripted language server: it answers
// each request with JSON in the shapes the real server sends, and its output is
// read in chunks of random size.
class Os {
    private static string output = "";

    public static function run(string exe, string[] args): OsResult {
        return new OsResult(Random::next(3), "line one\nline two\n" + args[0], Random::next(2) == 0 ? "" : "error: x\n");
    }

    public static function thisExecutable(): string {
        return "C:\\w\\bin\\mType\\Release\\x64\\mType.exe";
    }

    public static function spawn(string exe, string[] args, string cwd): int {
        return 1;
    }

    public static function procKill(int procId): void {
    }

    public static function pipeWrite(int procId, string data): int {
        string method = Os::field(data, "method");
        string id = Os::field(data, "id");
        if (indexOf(method, "completion") >= 0) {
            Os::answerCompletion(id);
        } else if (indexOf(method, "definition") >= 0) {
            Os::answerDefinition(id);
        } else if (indexOf(method, "formatting") >= 0) {
            Os::send("{ \"id\" : " + id + " ,\r\n \"result\" : [ {\"range\":" + Os::range(0) + ",\"newText\":\"    x\\n\"}, {\"range\":" + Os::range(2) + ",\"newText\":\"\"} ] }");
        } else if (indexOf(method, "didChange") >= 0 || indexOf(method, "didOpen") >= 0) {
            Os::publishDiagnostics();
        }
        return strLength(data);
    }

    public static function pipeReadStdout(int procId): string {
        int n = strLength(Os::output);
        if (n == 0) {
            return "";
        }
        int k = Random::next(3) == 0 ? 1 + Random::next(n) : n;
        string chunk = substring(Os::output, 0, k);
        Os::output = substring(Os::output, k, n - k);
        return chunk;
    }

    public static function pipeReadStderr(int procId): string {
        return Random::next(200) == 0 ? "warn: slow\n" : "";
    }

    private static function answerCompletion(string id): void {
        string body = "{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"result\":{\"isIncomplete\":false,\"items\":[";
        int n = Random::next(14);
        for (int i = 0; i < n; i = i + 1) {
            if (i > 0) {
                body = body + ", ";
            }
            string label = substring("abcdefghijklmnopqrstuvwxyz", Random::next(20), 1 + Random::next(5)) + i;
            string documentation = "\"plain\"";
            if (i % 3 == 0) {
                documentation = "{\"kind\":\"markdown\",\"value\":\"doc\\nline\"}";
            } else if (i % 3 == 1) {
                documentation = "null";
            }
            body = body + "{\"label\":\"" + label + "\", \"kind\": " + Random::next(25) + ", \"detail\":\"d\\t\\\"q\\\" \\u0041\", \"documentation\": " + documentation + ", \"sortText\":\"" + i + "\"}";
        }
        Os::send(body + "]}}");
    }

    private static function answerDefinition(string id): void {
        int kind = Random::next(4);
        if (kind == 0) {
            Os::send("{\"id\":" + id + ",\"result\":null}");
        } else if (kind == 1) {
            Os::send("{\"id\":" + id + ",\"result\":[{\"targetUri\":\"file:///C:/w/a.mt\",\"targetRange\":" + Os::range(1) + "}]}");
        } else {
            Os::send("{\"id\":" + id + ",\"result\":{\"uri\":\"file:///C:/w/src/m1.mt\",\"range\":" + Os::range(Random::next(4)) + "}}");
        }
    }

    private static function publishDiagnostics(): void {
        string body = "{\"method\":\"textDocument/publishDiagnostics\",\"params\":{\"uri\":\"file:///C:/w/a.mt\",\"diagnostics\":[";
        int n = Random::next(5);
        for (int i = 0; i < n; i = i + 1) {
            if (i > 0) {
                body = body + ",";
            }
            string code = i % 2 == 0 ? "\"MT-E0005\"" : "-12";
            body = body + "{\"range\":" + Os::range(i) + ",\"severity\":" + (1 + Random::next(4)) + ",\"code\":" + code + ",\"source\":\"mtype\",\"message\":\"Unexpected 'x' \\\\ here\", \"score\": 1.5e2, \"flag\": true}";
        }
        Os::send(body + "]}}");
        if (Random::next(5) == 0) {
            Os::send("{\"method\":\"window/logMessage\",\"params\":{\"type\":3,\"message\":\"hello " + n + "\"}}");
        }
    }

    private static function send(string body): void {
        Os::output = Os::output + "Content-Length: " + strLength(body) + "\r\n\r\n" + body;
    }

    private static function range(int line): string {
        return "{ \"start\": {\"line\": " + line + ", \"character\": " + Random::next(6) + "}, \"end\": {\"line\":" + line + ",\"character\":" + (6 + Random::next(5)) + "} }";
    }

    // The value of a field of the request, without its quotes.
    private static function field(string data, string name): string {
        int found = indexOf(data, "\"" + name + "\"");
        if (found < 0) {
            return "";
        }
        int i = found + strLength(name) + 2;
        int n = strLength(data);
        string value = "";
        while (i < n) {
            string c = substring(data, i, 1);
            if (c == "," || c == "}" || c == "]") {
                break;
            }
            if (c != ":" && c != " " && c != "\"") {
                value = value + c;
            }
            i = i + 1;
        }
        return value;
    }
}
