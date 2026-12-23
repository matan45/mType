// Test: a call to a builtin native has the type the native returns, so an int
// result converts where a float is asked for, as any int does.
import * from "../../lib/primitives/String.mt";

function half(float x): float { return x / 2; }
function lengthOf(string s): float { return strLength(s); }

string s = "hello";
print(strLength(s) + 1.5);
print(1.5 * strLength(s));
print(sqrt(16) + 1);
print(sqrt(16.0) * strLength(s));
print(strLength(s) / 2);
print(compareStrings("a", "b") * 0.5);
print(-strLength(s) + 0.5);
print(half(strLength(s)));
print(lengthOf("abc") + 0.25);

float f = strLength(s);
print(f / 2);
f = indexOf(s, "l");
print(f / 4);
f += strLength(s);
print(f + 0.5);
float chosen = strLength(s) > 3 ? strLength(s) : 0.5;
print(chosen / 2);

print(substring(s, 1, 2) + 3);
print(parsePrimitive(5) + 1);
print(toUpperCase(s) + strLength(s));
String box = new String("boxed");
print(strLength(box) + 0.5);
print(hashCode(s) == hashCode("hello"));

// A script's own function or method of the same name wins, with its own type.
function atan2(string text): string { return "mine " + text; }
print(atan2("a") + 1);

class Finder {
    public function compareStrings(string a, string b): float { return 2.5; }
    public function size(): int { return 3; }
    public function viaMethod(): float { return compareStrings("x", "y") + 1; }
    public function viaSize(): float { return size() + 0.5; }
    public static function sin(float x): string { return "sin " + x; }
    public static function viaStatic(): string { return sin(2.5) + "!"; }
}
Finder finder = new Finder();
print(finder.viaMethod());
print(finder.viaSize());
print(Finder::viaStatic());

// Hot enough to be compiled.
function mix(string t, int i): float { return strLength(t) + 0.5 * i + sqrt(4) * indexOfE(t); }
function indexOfE(string t): int { return strLength(t) - 1; }
float total = 0.0;
for (int i = 0; i < 2000; i++) { total += mix("abc", i) + strLength("ab"); }
print(total);
