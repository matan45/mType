import * from "../../../lib/collections/ArrayList.mt";
import * from "../../../lib/collections/HashMap.mt";
import * from "Os.mt";
import * from "../../../lib/primitives/String.mt";
import * from "JsonNode.mt";
import * from "LspTypes.mt";

// LspClient owns the language-server child process and drives the
// LSP/JSON-RPC protocol over stdio. Messages are framed with
// `Content-Length: N\r\n\r\n` headers per the spec. The server uses FULL
// document sync, so didChange just sends the entire buffer each time.
//
// Threading: there is no thread. pump() is called once per frame from
// EditorFrame.render(); it drains whatever bytes the OS pipe currently
// holds, parses any complete frames out of rxBuffer, and dispatches
// them. Outbound calls (didChange, requestCompletion, ...) write
// directly to the child's stdin; the buffer is small enough that
// WriteFile won't block in practice.
//
// Result delivery is poll-based, not callback-based: when a completion
// or definition response arrives, set *Ready = true and store the result
// on the client. EditorFrame checks each frame and consumes once.
class LspClient {
    public int procId;
    public bool initialized;
    public bool failed;
    public string failMessage;
    public string rxBuffer;
    public int nextRequestId;

    // Diagnostics keyed by file URI. Repopulated whole on each
    // publishDiagnostics notification (server sends a complete list, not
    // a delta). Keyed by boxed String (mType disallows primitive `string`
    // as a generic type argument).
    public HashMap<String, ArrayList<Diagnostic>> diagnosticsByUri;

    // Single-shot result inboxes. Cleared when consumed by the editor.
    public int pendingCompletionId;
    public bool completionReady;
    public ArrayList<CompletionItem> completionResult;

    public int pendingDefinitionId;
    public bool definitionReady;
    public Location? definitionResult;  // null if server returned no match

    public int pendingFormatId;
    public bool formatReady;
    public ArrayList<TextEdit> formatResult;

    // Server-side stderr lines and window/logMessage notifications,
    // surfaced in the OutputPane for debugging. Boxed String entries
    // because mType disallows primitive `string` as a generic argument.
    public ArrayList<String> serverLog;

    public constructor() {
        this.procId = 0;
        this.initialized = false;
        this.failed = false;
        this.failMessage = "";
        this.rxBuffer = "";
        this.nextRequestId = 1;
        this.diagnosticsByUri = new HashMap<String, ArrayList<Diagnostic>>();
        this.pendingCompletionId = 0;
        this.completionReady = false;
        this.completionResult = new ArrayList<CompletionItem>();
        this.pendingDefinitionId = 0;
        this.definitionReady = false;
        this.definitionResult = null;
        this.pendingFormatId = 0;
        this.formatReady = false;
        this.formatResult = new ArrayList<TextEdit>();
        this.serverLog = new ArrayList<String>();
    }

    // Spawn the server child and send `initialize` + `initialized`. If the
    // server binary is missing, sets failed=true and the editor proceeds
    // without LSP features.
    public function start(string serverExe, string workspaceRoot): void {
        string[] args = new string[0];
        this.procId = Os::spawn(serverExe, args, workspaceRoot);
        if (this.procId == 0) {
            this.failed = true;
            this.failMessage = "Could not spawn " + serverExe;
            return;
        }

        // initialize request.
        JsonNode initParams = JsonNode::objectNode();
        initParams.setInt("processId", 0);
        initParams.setString("rootUri", LspClient::pathToUri(workspaceRoot));
        initParams.setString("rootPath", workspaceRoot);
        initParams.set("capabilities", JsonNode::objectNode());
        initParams.set("clientInfo", LspClient::clientInfo());

        int initId = this.nextRequestId;
        this.nextRequestId = this.nextRequestId + 1;
        this.sendRequest(initId, "initialize", initParams);

        // We don't wait for the initialize response — the server tolerates
        // pipelined notifications and we don't gate any UI on the response.
        this.sendNotification("initialized", JsonNode::objectNode());
        this.initialized = true;
    }

    public function shutdown(): void {
        if (this.procId == 0) return;
        // Best-effort polite shutdown: send shutdown + exit, then kill.
        // Skipping the response wait since we're terminating immediately.
        int sid = this.nextRequestId;
        this.nextRequestId = this.nextRequestId + 1;
        this.sendRequest(sid, "shutdown", JsonNode::nullNode());
        this.sendNotification("exit", JsonNode::nullNode());
        Os::procKill(this.procId);
        this.procId = 0;
    }

    public function isReady(): bool {
        return this.procId != 0 && !this.failed && this.initialized;
    }

    // Notify server of a freshly opened file. languageId is "mtype".
    public function didOpen(string path, string content): void {
        if (!this.isReady()) return;
        JsonNode doc = JsonNode::objectNode();
        doc.setString("uri", LspClient::pathToUri(path));
        doc.setString("languageId", "mtype");
        doc.setInt("version", 1);
        doc.setString("text", content);
        JsonNode params = JsonNode::objectNode();
        params.set("textDocument", doc);
        this.sendNotification("textDocument/didOpen", params);
    }

    // Server uses FULL sync: send the whole buffer.
    public function didChange(string path, string content): void {
        if (!this.isReady()) return;
        JsonNode doc = JsonNode::objectNode();
        doc.setString("uri", LspClient::pathToUri(path));
        doc.setInt("version", 2);
        JsonNode change = JsonNode::objectNode();
        change.setString("text", content);
        JsonNode changes = JsonNode::arrayNode();
        changes.add(change);
        JsonNode params = JsonNode::objectNode();
        params.set("textDocument", doc);
        params.set("contentChanges", changes);
        this.sendNotification("textDocument/didChange", params);
    }

    public function didSave(string path, string content): void {
        if (!this.isReady()) return;
        JsonNode doc = JsonNode::objectNode();
        doc.setString("uri", LspClient::pathToUri(path));
        JsonNode params = JsonNode::objectNode();
        params.set("textDocument", doc);
        params.setString("text", content);
        this.sendNotification("textDocument/didSave", params);
    }

    // Request completion at (line, col). Editor polls completionReady
    // each frame to consume the result.
    public function requestCompletion(string path, int line, int col): void {
        if (!this.isReady()) return;
        JsonNode pos = JsonNode::objectNode();
        pos.setInt("line", line);
        pos.setInt("character", col);
        JsonNode doc = JsonNode::objectNode();
        doc.setString("uri", LspClient::pathToUri(path));
        JsonNode params = JsonNode::objectNode();
        params.set("textDocument", doc);
        params.set("position", pos);

        int id = this.nextRequestId;
        this.nextRequestId = this.nextRequestId + 1;
        this.pendingCompletionId = id;
        this.completionReady = false;
        this.completionResult = new ArrayList<CompletionItem>();
        this.sendRequest(id, "textDocument/completion", params);
    }

    // Ask the server to format the whole document. tabSize/insertSpaces
    // are required by the LSP FormattingOptions schema; we pick sensible
    // defaults matching the editor's current TextEditor settings.
    public function requestFormat(string path): void {
        if (!this.isReady()) return;
        JsonNode opts = JsonNode::objectNode();
        opts.setInt("tabSize", 4);
        opts.setBool("insertSpaces", true);
        JsonNode doc = JsonNode::objectNode();
        doc.setString("uri", LspClient::pathToUri(path));
        JsonNode params = JsonNode::objectNode();
        params.set("textDocument", doc);
        params.set("options", opts);

        int id = this.nextRequestId;
        this.nextRequestId = this.nextRequestId + 1;
        this.pendingFormatId = id;
        this.formatReady = false;
        this.formatResult = new ArrayList<TextEdit>();
        this.sendRequest(id, "textDocument/formatting", params);
    }

    public function requestDefinition(string path, int line, int col): void {
        if (!this.isReady()) return;
        JsonNode pos = JsonNode::objectNode();
        pos.setInt("line", line);
        pos.setInt("character", col);
        JsonNode doc = JsonNode::objectNode();
        doc.setString("uri", LspClient::pathToUri(path));
        JsonNode params = JsonNode::objectNode();
        params.set("textDocument", doc);
        params.set("position", pos);

        int id = this.nextRequestId;
        this.nextRequestId = this.nextRequestId + 1;
        this.pendingDefinitionId = id;
        this.definitionReady = false;
        this.definitionResult = null;
        this.sendRequest(id, "textDocument/definition", params);
    }

    // Drain whatever bytes the server has emitted, parse any complete
    // Content-Length frames, and dispatch their JSON. Safe to call
    // multiple times per frame; cheap when there's no incoming traffic.
    public function pump(): void {
        if (this.procId == 0 || this.failed) return;

        // Drain stderr first so server bring-up errors show up early.
        string err = Os::pipeReadStderr(this.procId);
        if (strLength(err) > 0) {
            this.serverLog.add(new String(err));
        }

        string chunk = Os::pipeReadStdout(this.procId);
        if (strLength(chunk) > 0) {
            this.rxBuffer = this.rxBuffer + chunk;
        }

        // Frame loop: pull complete `Content-Length:N\r\n\r\n<body>` units
        // out of rxBuffer until the buffer is exhausted or we hit a partial
        // frame. The header is ASCII so byte-indexing is safe.
        while (true) {
            int hdrEnd = indexOf(this.rxBuffer, "\r\n\r\n");
            if (hdrEnd < 0) return;
            int contentLen = LspClient::parseContentLength(
                substring(this.rxBuffer, 0, hdrEnd));
            int totalNeeded = hdrEnd + 4 + contentLen;
            if (strLength(this.rxBuffer) < totalNeeded) return;

            string body = substring(this.rxBuffer, hdrEnd + 4, contentLen);
            int rest = strLength(this.rxBuffer) - totalNeeded;
            this.rxBuffer = substring(this.rxBuffer, totalNeeded, rest);

            JsonNode msg = JsonNode::parse(body);
            if (msg.isObject()) {
                this.dispatch(msg);
            }
        }
    }

    private function dispatch(JsonNode msg): void {
        // Server-pushed notifications (no id, has method).
        if (msg.has("method")) {
            string method = msg.getString("method");
            if (method == "textDocument/publishDiagnostics") {
                this.handlePublishDiagnostics(msg.getObject("params"));
            } else if (method == "window/logMessage" || method == "window/showMessage") {
                JsonNode p = msg.getObject("params");
                this.serverLog.add(new String("[lsp] " + p.getString("message")));
            }
            return;
        }

        // Response to one of our requests.
        if (msg.has("id")) {
            int id = msg.getInt("id");
            if (id == this.pendingCompletionId && id != 0) {
                this.handleCompletionResponse(msg);
                this.pendingCompletionId = 0;
            } else if (id == this.pendingDefinitionId && id != 0) {
                this.handleDefinitionResponse(msg);
                this.pendingDefinitionId = 0;
            } else if (id == this.pendingFormatId && id != 0) {
                this.handleFormatResponse(msg);
                this.pendingFormatId = 0;
            }
        }
    }

    private function handlePublishDiagnostics(JsonNode params): void {
        string uri = params.getString("uri");
        ArrayList<Diagnostic> diags = new ArrayList<Diagnostic>();
        JsonNode arr = params.getArray("diagnostics");
        for (int i = 0; i < arr.arrVal.size(); i = i + 1) {
            JsonNode d = arr.arrVal.get(i);
            diags.add(LspClient::diagnosticFromNode(d));
        }
        this.diagnosticsByUri.put(new String(uri), diags);
    }

    private function handleCompletionResponse(JsonNode msg): void {
        ArrayList<CompletionItem> items = new ArrayList<CompletionItem>();
        JsonNode result = msg.get("result");
        if (result.isObject()) {
            // CompletionList { isIncomplete, items: [...] }
            JsonNode arr = result.getArray("items");
            for (int i = 0; i < arr.arrVal.size(); i = i + 1) {
                items.add(LspClient::completionItemFromNode(arr.arrVal.get(i)));
            }
        } else if (result.isArray()) {
            // CompletionItem[]
            for (int i = 0; i < result.arrVal.size(); i = i + 1) {
                items.add(LspClient::completionItemFromNode(result.arrVal.get(i)));
            }
        }
        this.completionResult = items;
        this.completionReady = true;
    }

    private function handleFormatResponse(JsonNode msg): void {
        ArrayList<TextEdit> edits = new ArrayList<TextEdit>();
        JsonNode result = msg.get("result");
        if (result.isArray()) {
            for (int i = 0; i < result.arrVal.size(); i = i + 1) {
                JsonNode e = result.arrVal.get(i);
                LspRange r = LspClient::rangeFromNode(e.getObject("range"));
                edits.add(new TextEdit(r, e.getString("newText")));
            }
        }
        this.formatResult = edits;
        this.formatReady = true;
    }

    private function handleDefinitionResponse(JsonNode msg): void {
        JsonNode result = msg.get("result");
        Location? loc = null;
        if (result.isObject()) {
            loc = LspClient::locationFromNode(result);
        } else if (result.isArray() && result.arrVal.size() > 0) {
            // The server may return Location[] or LocationLink[]; for v1 we
            // pick the first and treat LocationLink the same as Location
            // (same key names for uri and target range).
            JsonNode first = result.arrVal.get(0);
            if (first.has("uri")) {
                loc = LspClient::locationFromNode(first);
            } else if (first.has("targetUri")) {
                loc = LspClient::locationLinkFromNode(first);
            }
        }
        this.definitionResult = loc;
        this.definitionReady = true;
    }

    // ---- Wire helpers ----

    private function sendRequest(int id, string method, JsonNode params): void {
        JsonNode env = JsonNode::objectNode();
        env.setString("jsonrpc", "2.0");
        env.setInt("id", id);
        env.setString("method", method);
        env.set("params", params);
        this.sendFramed(env.toJsonString());
    }

    private function sendNotification(string method, JsonNode params): void {
        JsonNode env = JsonNode::objectNode();
        env.setString("jsonrpc", "2.0");
        env.setString("method", method);
        env.set("params", params);
        this.sendFramed(env.toJsonString());
    }

    private function sendFramed(string body): void {
        if (this.procId == 0) return;
        int len = strLength(body);
        string framed = "Content-Length: " + len + "\r\n\r\n" + body;
        Os::pipeWrite(this.procId, framed);
    }

    // ---- Static helpers ----

    private static function clientInfo(): JsonNode {
        JsonNode info = JsonNode::objectNode();
        info.setString("name", "mType-code-editor");
        info.setString("version", "0.1.0");
        return info;
    }

    public static function pathToUri(string path): string {
        // Conservative file:// URI builder. Backslashes → forward slashes,
        // drive-letter paths get a leading slash. Spaces/encoding aren't
        // escaped — fine for typical project paths.
        int n = strLength(path);
        string out = "";
        int i = 0;
        while (i < n) {
            string c = substring(path, i, 1);
            if (c == "\\") {
                out = out + "/";
            } else {
                out = out + c;
            }
            i = i + 1;
        }
        if (n >= 2 && substring(out, 1, 1) == ":") {
            return "file:///" + out;
        }
        if (strLength(out) > 0 && substring(out, 0, 1) != "/") {
            return "file:///" + out;
        }
        return "file://" + out;
    }

    public static function uriToPath(string uri): string {
        // Inverse of pathToUri for the local-file shape we emit, plus the
        // standard "file:///C:/foo" form a server would echo back.
        string prefix = "file://";
        int pl = strLength(prefix);
        string body = uri;
        if (strLength(uri) >= pl && substring(uri, 0, pl) == prefix) {
            body = substring(uri, pl, strLength(uri) - pl);
        }
        // Strip the leading slash before a drive letter on Windows.
        if (strLength(body) >= 3
            && substring(body, 0, 1) == "/"
            && substring(body, 2, 1) == ":") {
            body = substring(body, 1, strLength(body) - 1);
        }
        // Re-emit with backslashes when the path looks like a Windows path
        // ("X:..."), so tab.path comparisons against Fs::currentDir() output
        // don't fail purely on slash style.
        if (strLength(body) >= 2 && substring(body, 1, 1) == ":") {
            string out = "";
            int n = strLength(body);
            int i = 0;
            while (i < n) {
                string c = substring(body, i, 1);
                if (c == "/") {
                    out = out + "\\";
                } else {
                    out = out + c;
                }
                i = i + 1;
            }
            return out;
        }
        return body;
    }

    private static function parseContentLength(string headerBlock): int {
        int marker = indexOf(headerBlock, "Content-Length:");
        if (marker < 0) return 0;
        int start = marker + strLength("Content-Length:");
        int n = strLength(headerBlock);
        // Skip whitespace.
        while (start < n) {
            string c = substring(headerBlock, start, 1);
            if (c == " " || c == "\t") {
                start = start + 1;
            } else {
                break;
            }
        }
        int end = start;
        while (end < n) {
            string c = substring(headerBlock, end, 1);
            if (c == "\r" || c == "\n") break;
            end = end + 1;
        }
        string num = substring(headerBlock, start, end - start);
        // parseIntStr is private to JsonNode; reimplement locally to avoid
        // exposing it more broadly.
        int value = 0;
        int i = 0;
        int nl = strLength(num);
        while (i < nl) {
            string c = substring(num, i, 1);
            int d = 0;
            if (c == "0") d = 0; else if (c == "1") d = 1;
            else if (c == "2") d = 2; else if (c == "3") d = 3;
            else if (c == "4") d = 4; else if (c == "5") d = 5;
            else if (c == "6") d = 6; else if (c == "7") d = 7;
            else if (c == "8") d = 8; else if (c == "9") d = 9;
            else { return value; }
            value = value * 10 + d;
            i = i + 1;
        }
        return value;
    }

    private static function rangeFromNode(JsonNode r): LspRange {
        JsonNode s = r.getObject("start");
        JsonNode e = r.getObject("end");
        LspPosition sp = new LspPosition(s.getInt("line"), s.getInt("character"));
        LspPosition ep = new LspPosition(e.getInt("line"), e.getInt("character"));
        return new LspRange(sp, ep);
    }

    private static function diagnosticFromNode(JsonNode d): Diagnostic {
        LspRange range = LspClient::rangeFromNode(d.getObject("range"));
        int severity = d.getInt("severity");
        string code = "";
        // `code` may be string or number per LSP; normalize to string.
        JsonNode cn = d.get("code");
        if (cn.isString()) code = cn.strVal;
        else if (cn.isInt()) code = "" + cn.intVal;
        string source = d.getString("source");
        string message = d.getString("message");
        return new Diagnostic(range, severity, code, source, message);
    }

    private static function completionItemFromNode(JsonNode it): CompletionItem {
        string label = it.getString("label");
        int kind = it.getInt("kind");
        string detail = it.getString("detail");
        string doc = "";
        JsonNode d = it.get("documentation");
        if (d.isString()) doc = d.strVal;
        else if (d.isObject()) doc = d.getString("value");
        string insertText = it.getString("insertText");
        string sortText = it.getString("sortText");
        string filterText = it.getString("filterText");
        return new CompletionItem(label, kind, detail, doc, insertText, sortText, filterText);
    }

    private static function locationFromNode(JsonNode n): Location {
        string uri = n.getString("uri");
        LspRange range = LspClient::rangeFromNode(n.getObject("range"));
        return new Location(uri, range);
    }

    private static function locationLinkFromNode(JsonNode n): Location {
        // LocationLink shape: targetUri + targetRange (or targetSelectionRange).
        string uri = n.getString("targetUri");
        JsonNode r = n.get("targetSelectionRange");
        if (!r.isObject()) r = n.getObject("targetRange");
        return new Location(uri, LspClient::rangeFromNode(r));
    }
}
