// JIT code has its own null for a `null` literal: joined to a string in a hot
// function it read "<object>".
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function literal(int n): string {
    string s = "";
    for (int i = 0; i < n; i++) { s = "a" + null; }
    return s;
}
function literalFirst(int n): string {
    string s = "";
    for (int i = 0; i < n; i++) { s = null + "a"; }
    return s;
}
function local(int n): string {
    string s = "";
    for (int i = 0; i < n; i++) {
        String? t = null;
        Int? k = null;
        s = "t=" + t + ", k=" + k;
    }
    return s;
}
function interpolated(int n): string {
    string s = "";
    for (int i = 0; i < n; i++) {
        String? t = null;
        s = $"<{t}>";
    }
    return s;
}

print(literal(3) + " " + literal(3000));
print(literalFirst(3) + " " + literalFirst(3000));
print(local(3) + " " + local(3000));
print(interpolated(3) + " " + interpolated(3000));
