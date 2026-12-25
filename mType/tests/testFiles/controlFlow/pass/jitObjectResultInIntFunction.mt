// MYT-754: a function with only ints that calls one whose result is an object
// or a string was never compiled.
class Made { public int id; public constructor(int id) { this.id = id; } }
function next(int i): int { return i + 1; }
function make(int i): Made { return new Made(next(i)); }
function name(int i): string { return "n" + next(i); }
function objectResult(int i): int { for (int k = 0; k < 2; k++) { i = i + k; } make(i); return i % 7; }
function textResult(int i): int { name(i); return i % 5; }
int sum = 0;
for (int i = 0; i < 3000; i++) { sum = sum + objectResult(i) + textResult(i); }
print(sum);
