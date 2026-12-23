// MYT-646: a JIT-compiled top-level function that calls a void top-level
// function. The bytecode contract is that every call leaves one value (a void
// body ends PUSH_NULL; RETURN_VALUE, and a call statement is followed by POP),
// but the JIT pushed nothing for a void callee. The POP then took the stack
// model to -1 and compiling the caller (at its 100th call) wrote outside the
// slot-hint vector: heap corruption (0xC0000374) or an access violation.
// Each case below has its own functions so that each one tiers up.

// a: f(int) void -> g(int) void with an empty body (the ticket's repro)
function aCallee(int x): void { }
function aCaller(int x): void { aCallee(x); }

// b: f() void -> g() void
function bCallee(): void { }
function bCaller(): void { bCallee(); }

// c: f(int) void -> g() void
function cCallee(): void { }
function cCaller(int x): void { cCallee(); }

// d: f() void -> g(int) void
function dCallee(int x): void { }
function dCaller(): void { dCallee(7); }

// e: the callee has a body (it writes a global)
int eSum = 0;
function eCallee(int x): void { eSum = eSum + x; }
function eCaller(int x): void { eCallee(x); }

// f: a non-void caller, f(int): int { g(x); return 1; }
function fCallee(int x): void { }
function fCaller(int x): int { fCallee(x); return 1; }

// g: the caller's locals stay live across two void calls
function gCallee(int x): void { }
function gCaller(int x): int {
    int before = x * 2;
    gCallee(x);
    int after = before + 1;
    gCallee(after);
    return after;
}

// h: the loop runs inside a function instead of at the top level
function hCallee(int x): void { }
function hCaller(int x): void { hCallee(x); }
function runInFunction(int n): int {
    int count = 0;
    for (int i = 0; i < n; i = i + 1) {
        hCaller(i);
        count = count + 1;
    }
    return count;
}

// Controls: shapes that already worked (instance and static void calls, and a
// void function calling a non-void one).
class Holder {
    public int hits;
    public constructor() { this.hits = 0; }
    public function touch(int x): void { this.hits = this.hits + 1; }
    public function drive(int x): void { this.touch(x); }
    public static function sTouch(int x): void { }
    public static function sDrive(int x): void { Holder::sTouch(x); }
}
function intCallee(int x): int { return x + 1; }
function voidToInt(int x): void { intCallee(x); }

int n = 250;
for (int i = 0; i < n; i = i + 1) { aCaller(i); }
print("a ok");
for (int i = 0; i < n; i = i + 1) { bCaller(); }
print("b ok");
for (int i = 0; i < n; i = i + 1) { cCaller(i); }
print("c ok");
for (int i = 0; i < n; i = i + 1) { dCaller(); }
print("d ok");
for (int i = 0; i < n; i = i + 1) { eCaller(i); }
print("e sum=" + eSum);
int fTotal = 0;
for (int i = 0; i < n; i = i + 1) { fTotal = fTotal + fCaller(i); }
print("f total=" + fTotal);
int gTotal = 0;
for (int i = 0; i < n; i = i + 1) { gTotal = gTotal + gCaller(i); }
print("g total=" + gTotal);
print("h count=" + runInFunction(n));

Holder holder = new Holder();
for (int i = 0; i < n; i = i + 1) {
    holder.drive(i);
    Holder::sDrive(i);
    voidToInt(i);
}
print("controls hits=" + holder.hits);

// Expected output:
// a ok
// b ok
// c ok
// d ok
// e sum=31125
// f total=250
// g total=62500
// h count=250
// controls hits=250
