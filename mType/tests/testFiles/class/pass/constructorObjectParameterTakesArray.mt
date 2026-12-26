import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

// MYT-750: an array goes into an Object parameter of a constructor, as it
// does into one of a function or method.
class Apple { public constructor() { } }

class Holder {
    public Object content;
    public constructor(Object content) { this.content = content; }
    public function put(Object content): void { this.content = content; }
}
class Box<T> {
    public T content;
    public constructor(T content) { this.content = content; }
}
class Two {
    public string text;
    public constructor(int n, Object content) { this.text = "Object"; }
    public constructor(string s, Object content) { this.text = "string, Object"; }
}

function describe(Object content): string {
    if (content isClassOf int[]) { return "int[]"; }
    if (content isClassOf Int[]) { return "Int[]"; }
    if (content isClassOf Apple[]) { return "Apple[]"; }
    return "something else";
}

print(describe(new Holder(new Int[1]).content));
print(describe(new Holder([1, 2]).content));
print(describe(new Holder([new Apple()]).content));
print(describe(new Box<Object>(new Int[1]).content));
print(new Two(1, [1, 2]).text + " " + new Two("a", new Apple[2]).text);

Holder holder = new Holder([1]);
holder.put(new Apple[1]);
print(describe(holder.content));

class Maker<T> {
    public constructor() { }
    public function plain(): Holder { return new Holder(new T[1]); }
    public function boxed(): Box<Object> { return new Box<Object>(new T[1]); }
}
print(describe(new Maker<Int>().plain().content));
print(describe(new Maker<Apple>().boxed().content));
