// MYT-738: a caught exception leaves nothing on the operand stack: neither
// itself, nor what the interrupted expression had computed. Each of the loops
// goes on for longer than it takes to compile what it calls.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/NullPointerException.mt";
import * from "../../lib/exceptions/ClassCastException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

interface Rule { function apply(int x): int; }

class Animal { public constructor() {} }
class Cat extends Animal {
    public int lives = 9;
    public constructor() : super() {}
    public function cry(): string { throw new IllegalStateException("cry"); }
}

function odd(int i): int {
    if (i % 2 == 1) { throw new IllegalStateException("odd " + i); }
    return i;
}

function three(int a, int b, int c): int { return a * 100 + b * 10 + c; }
function use(int a, Rule rule, int b): int { return a + rule.apply(b); }
function asCat(Animal a): Cat { return (Cat) a; }

// Thrown in the third argument, with the others computed.
function inArguments(int rounds): int {
    int caught = 0;
    for (int i = 0; i < rounds; i++) {
        int before = i;
        try {
            before = three(i, i + 1, odd(i)) + three(1, odd(i + 1), 2);
        } catch (IllegalStateException e) {
            caught++;
        }
        if (before != i) { print("changed at " + i); }
    }
    return caught;
}

function inText(int rounds): string {
    string text = "";
    for (int i = 0; i < rounds; i++) {
        try {
            text = "<" + i + odd(i) + ">" + odd(i / 2);
        } catch (Exception e) {
            if (i > rounds - 3) { text = text + "!" + e.getMessage(); }
        } finally {
            if (i > rounds - 3) { text = text + "."; }
        }
    }
    return text;
}

// A try inside an expression: the operands around the lambda's call stay.
function inLambda(int rounds): int {
    int sum = 0;
    for (int i = 0; i < rounds; i++) {
        sum = sum + use(1000, (x) -> {
            try {
                return three(1, 2, odd(x));
            } catch (Exception e) {
                return 7;
            } finally {
                x = 0;
            }
        }, i) * 2;
    }
    return sum;
}

function byNatives(int rounds): string {
    int[] cells = new int[3];
    Animal animal = new Animal();
    Cat[] none = new Cat[1];
    int bounds = 0;
    int casts = 0;
    int nulls = 0;
    for (int i = 0; i < rounds; i++) {
        try {
            cells[i % 6] = 1 + cells[i % 6];
        } catch (IndexOutOfBoundsException e) {
            bounds++;
        }
        try {
            print("no cat has " + (1 + asCat(animal).lives));
        } catch (ClassCastException e) {
            casts++;
        }
        try {
            print("no cat has " + (2 + none[0].lives));
        } catch (NullPointerException e) {
            nulls++;
        }
    }
    return bounds + " " + casts + " " + nulls + " " + cells[0];
}

print(inArguments(1200));
print(inText(1200));
print(inLambda(1200));
print(byNatives(1200));

int caught = 0;
for (int i = 0; i < 1200; i++) {
    try {
        print("never " + three(1, 2, odd(i * 2 + 1)));
    } catch (Exception e) {
        caught++;
    }
}
print(caught);
Cat cat = new Cat();
try {
    print("the cat says " + cat.cry());
} catch (Exception e) {
    print(e.getMessage());
}
