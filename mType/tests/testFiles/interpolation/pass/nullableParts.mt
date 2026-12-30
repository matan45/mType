// Every part of an interpolated string may be null, in any place.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";
import { Bool } from "../../lib/primitives/Bool.mt";

class User {
    public String? title;
    public Int? age;
    public User? friend;
    public constructor() {}
    public function name(): String? { return this.title; }
}

class Point {
    public int x = 1;
    public constructor() {}
    @Override
    public function toString(): string { return $"({this.x})"; }
}

function show(String? s, Int? n, Bool? b): string {
    return $"{s}{n}{b}";
}

User u = new User();
print($"{u.title}");
print($"{u.title} {u.age}");
print($"{u.title}!");
print($"a {u.title}");
print($"a {u.title} b");
print($"{u.title}{u.age}");
print($"{u.age}{u.title}{u.friend}");
print($"{u.name()} {u.friend} {null}");
print($"{null}{null}");
u.title = new String("Dr");
u.age = new Int(7);
print($"{u.title} {u.age}");
print($"{u.title}{u.age}");
print($"{u.name()}!");

print(show(null, null, null));
print(show(new String("s"), new Int(1), new Bool(true)));

Point? p = null;
print($"{p}{p}");
p = new Point();
print($"{p}{p}");

// In a loop, and in a string box.
function repeat(Int? n, String? s): string {
    string last = "";
    for (int i = 0; i < 3000; i++) {
        last = $"{n}{s}{i}";
    }
    return last;
}
print(repeat(null, null));
String box = $"{u.title} {u.friend}";
print(box.length());
