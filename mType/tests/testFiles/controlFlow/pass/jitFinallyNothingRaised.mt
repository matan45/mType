// MYT-754: a `finally` after a `try` in which compiled code can raise nothing.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

int finished = 0;

function next(int i): int { return i + 1; }

function plain(int i): int {
    int r = 0;
    try { r = i + 1; } finally { r = r + 1; }
    return r;
}

function withCatch(int i): int {
    int r = 0;
    try { r = next(i); } catch (Exception e) { r = 1000; } finally { r = r + 1; }
    return r;
}

function returned(int i): int {
    try { return i * 2; } finally { finished = finished + 1; }
}

function returnedText(int i): string {
    string text = "n";
    try { if (i % 2 == 0) { return text + i; } text = "odd"; } finally { finished = finished + 1; }
    return text;
}

function nested(int i): int {
    int r = i;
    try {
        try { r = r + 1; } finally { r = r * 2; }
        if (r % 3 == 0) { return r; }
    } finally {
        try { r = r + 5; } finally { finished = finished + 1; }
    }
    return r + 1;
}

function endsInFinally(int i): int {
    try { i = i + 1; } finally { return i * 3; }
}

function loops(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        try {
            if (i % 5 == 0) { continue; }
            if (i == n - 3) { break; }
            sum = sum + i;
        } finally {
            sum = sum + 1;
        }
    }
    return sum;
}

function loopInFinally(int n): int {
    int sum = 0;
    try { sum = n; } finally { for (int i = 0; i < n; i++) { sum = sum + i; } }
    return sum;
}

int total = 0;
string last = "";
for (int i = 0; i < 1500; i++) {
    total = total + plain(i) + withCatch(i) + returned(i) + nested(i) + endsInFinally(i) + loops(i % 20);
    last = returnedText(i);
}
print(total + " " + last + " " + finished);
print(loops(2000) + " " + loopInFinally(2000));

int here = 0;
for (int i = 0; i < 2000; i++) {
    try { here = here + i; } finally { here = here % 1003; }
}
print(here);
