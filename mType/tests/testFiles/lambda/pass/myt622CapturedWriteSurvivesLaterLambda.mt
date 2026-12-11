// MYT-622: a lambda's write to a captured local is kept when the function
// creates another lambda afterwards. Creating the second lambda registered
// every captured local again from the function's stack slot, which a lambda's
// store never reaches, so the first lambda's write was overwritten.
// Nested lambdas: a variable the creating lambda had itself captured stays in
// the frame of the function that declared it, so a nested lambda's write is
// seen by that function and by the lambda in between.

import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/primitives/Int.mt";

function apply(Function<Int, Int> f, Int x): Int { return f.apply(x); }
function run(Consumer<Int> c, Int x): void { c.accept(x); }
function get(Supplier<Int> s): Int { return s.get(); }

function singleLambda(): void {
    int calls = 0;
    Int r = apply(k -> { calls = calls + 1; return new Int(6); }, new Int(1));
    print("single lambda: " + calls);
}

// The ticket's repro.
function laterLambda(): void {
    int calls = 0;
    Int r = apply(k -> { calls = calls + 1; return new Int(6); }, new Int(1));
    run(k -> { print("second lambda runs"); }, new Int(1));
    print("later lambda: " + calls);
}

function threeLambdas(): void {
    int a = 0;
    int b = 0;
    run(k -> { a = a + 1; }, new Int(1));
    run(k -> { b = b + 2; }, new Int(1));
    run(k -> { a = a + 4; b = b + 8; }, new Int(1));
    print("three lambdas: " + a + " " + b);
}

// A stored lambda keeps writing after the function assigned the variable and
// created another lambda.
function storedLambdas(): void {
    int calls = 0;
    Consumer<Int> first = k -> { calls = calls + 1; };
    calls = 10;
    first.accept(new Int(1));
    Consumer<Int> second = k -> { calls = calls + 100; };
    first.accept(new Int(1));
    second.accept(new Int(1));
    print("stored lambdas: " + calls);
}

function nestedWrite(): void {
    int calls = 0;
    run(k -> { run(j -> { calls = calls + 1; }, new Int(1)); }, new Int(1));
    print("nested write: " + calls);
}

function nestedRead(): void {
    int calls = 0;
    run(k -> {
        calls = calls + 5;
        Int seen = get(() -> new Int(calls));
        print("nested read: " + seen.getValue());
    }, new Int(1));
    print("nested read, outer: " + calls);
}

function nestedInterleaved(): void {
    int calls = 0;
    run(k -> {
        calls = calls + 1;
        run(j -> { calls = calls + 10; }, new Int(1));
        calls = calls + 100;
    }, new Int(1));
    print("nested interleaved: " + calls);
}

function loopAccumulate(): void {
    int total = 0;
    int[] xs = [1, 2, 3];
    for (int x : xs) {
        int y = x;
        run(k -> { total = total + y; }, new Int(1));
    }
    run(k -> { print("loop accumulate, inside: " + total); }, new Int(1));
    print("loop accumulate: " + total);
}

singleLambda();
laterLambda();
threeLambdas();
storedLambdas();
nestedWrite();
nestedRead();
nestedInterleaved();
loopAccumulate();

// Expected output:
// single lambda: 1
// second lambda runs
// later lambda: 1
// three lambdas: 5 10
// stored lambdas: 112
// nested write: 1
// nested read: 5
// nested read, outer: 5
// nested interleaved: 111
// loop accumulate, inside: 6
// loop accumulate: 6
