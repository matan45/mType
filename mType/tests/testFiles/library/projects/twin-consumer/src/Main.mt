import * from "primitives/Int.mt";
import * from "primitives/String.mt";
import lib "TwinLib";

// Shifts this program's constant pool and offsets against the library's.
string pad1 = "p1";
string pad2 = "p2";
string pad3 = "p3";

// The main program and the library both compile this class; each program has
// its own constant pool, function table and code for it.
class Twin {
    public int n;
    public constructor(int n) { this.n = n; }
    public function weigh(string s): int { return this.n + s.length(); }
    public function size(int k): int {
        int r = 0;
        if (k > 2) { r = this.n + k; } else { r = this.weigh("lib") + k; }
        return r;
    }
    public function text(int k): string {
        string a = "x" + this.n;
        if (k == 1) { return a + "same"; }
        return a + "other";
    }
}

class TwinHelper {
    public static function scale(int x): int {
        int r = x;
        if (x > 0) { r = r * 2; }
        return r;
    }
}

class MainShape extends LibShape {
    public constructor() : super() { }
    public function area(int x): int {
        int a = TwinHelper::scale(x);
        return a + TwinHelper::scale(x);
    }
}

class MainTwin {
    public static function helperLoop(int n): int {
        int t = 0;
        for (int i = 0; i < n; i++) { t = t + TwinHelper::scale(1); }
        return t;
    }
    public static function run(Twin d, int n): int {
        int t = 0;
        for (int i = 0; i < n; i++) { t = t + d.text(i % 2).length() + d.size(i % 4); }
        return t;
    }
}

class App {
    // MYT-719: hot in the main program, then in the library, then here again.
    public static function sameClass(): void {
        Twin d = new Twin(5);
        print("sameClass: " + MainTwin::run(d, 9000) + " " + LibTwin::run(d, 9000) + " " +
              LibTwin::run(d, 9000) + " " + MainTwin::run(d, 9000));
    }
    public static function libraryStatics(): void {
        int t = 0;
        for (int i = 0; i < 3000; i++) { t = t + LibTwin::chain(i % 10); }
        print("libraryStatics: " + t + " " + LibTwin::chainLoop(3000) + " " + LibTwin::chainLoop(3000));
    }
    public static function libraryFunctions(): void {
        int t = 0;
        for (int i = 0; i < 3000; i++) { t = t + libTwoSteps(i % 10); }
        print("libraryFunctions: " + t);
    }
    public static function libraryRecursion(): void {
        int t = 0;
        for (int i = 0; i < 300; i++) { t = t + LibTwin::depth(20); }
        print("libraryRecursion: " + t + " " + LibTwin::depth(600));
    }
    public static function sameHelper(): void {
        print("sameHelper: " + MainTwin::helperLoop(3000) + " " + LibTwin::helperLoop(3000) + " " +
              MainTwin::helperLoop(3000) + " " + LibTwin::helperLoop(3000));
    }
    public static function overrides(): void {
        LibShape base = new LibShape();
        LibShape main = new MainShape();
        print("overrides: " + LibTwin::areas(base, 3000) + " " + LibTwin::areas(main, 3000) + " " +
              LibTwin::areas(base, 3000) + " " + LibTwin::areas(main, 3000));
    }
    public static function main(): void {
        App::overrides();
        App::sameHelper();
        App::sameClass();
        App::libraryStatics();
        App::libraryFunctions();
        App::libraryRecursion();
    }
}
App::main();
