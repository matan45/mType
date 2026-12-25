// What a plugin raises, and what __plugin_load and __plugin_unload refuse, are
// exceptions the script can catch. PluginTestSuite registers __native__raise.
import * from "../lib/exceptions/Exception.mt";
import * from "../lib/exceptions/RuntimeException.mt";
import * from "../lib/exceptions/IllegalArgumentException.mt";
import * from "../lib/exceptions/IllegalStateException.mt";

class ShaderError extends Exception {
    public constructor(string message): super(message) {}
}
class NoError { public constructor() {} }

class App {
    private static int cleanups = 0;

    private static function raise(string type): string {
        try {
            __native__raise(type, "line 3");
            return "nothing";
        } catch (ShaderError e) {
            return "ShaderError(" + e.getMessage() + ")";
        } catch (IllegalArgumentException e) {
            return "IllegalArgumentException(" + e.getMessage() + ")";
        } catch (RuntimeException e) {
            return "RuntimeException(" + e.getMessage() + ")";
        } finally {
            App::cleanups = App::cleanups + 1;
        }
    }
    private static function missing(): string {
        try {
            __native__missing(1);
            return "nothing";
        } catch (IllegalStateException e) {
            return e.getMessage();
        }
    }

    // Each kind of error `n` times, so the last ones come from compiled code.
    public static function raised(int n): string {
        string seen = "";
        for (int i = 0; i < n; i++) {
            seen = App::raise("ShaderError") + " " + App::raise("IllegalArgumentException") + " " +
                   App::raise("NoError") + " " + App::raise("TestError") + " " + App::missing();
        }
        return seen + " " + App::cleanups;
    }
    public static function refusedFiles(): string {
        string seen = "";
        try { __plugin_load("no_such_plugin.dll"); } catch (RuntimeException e) { seen = e.getMessage(); }
        try { __plugin_unload("no_such_plugin.dll"); } catch (RuntimeException e) { seen = seen + "|" + e.getMessage(); }
        return seen;
    }
}
