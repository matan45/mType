import * from "../../lib/exceptions/Exception.mt";
// MYT-721: a call of an overloaded function has the return type of the overload
// that runs; it was typed as the last one declared. An overload without
// parameters runs whatever the declaration order.
function twice(int x): int { return x * 2; }
function twice(string s): string { return s + s; }
int number = twice(4);
string text = twice("ab");
print(number + 1);
print(text);
print(later(1.5) + 0.5);

function greet(): string { return "nobody"; }
function greet(string name): string { return "hi " + name; }
function pick(int x): bool { return x > 0; }
function pick(): int {
    try {
        throw new Exception("pick");
    } catch (Exception e) {
        return 7;
    }
}
function pick(string s): string {
    try {
        throw new Exception(s);
    } catch (Exception e) {
        return e.getMessage();
    }
}

class User {
    public function doubled(int x): int { return twice(x); }
    public static function name(): string { return greet(); }
    public function picked(): int { return pick() + 1; }
}
User user = new User();
print(user.doubled(5));
print(User::name());
print(greet("ann"));
print(user.picked());
print(pick(1));
print(pick("message"));

int total = 0;
for (int i = 0; i < 20000; i++) {
    total = total + twice(i) - i + pick();
}
print(total);

function later(float f): float { return f; }
function later(int x): string { return "later"; }
print(later(1));
