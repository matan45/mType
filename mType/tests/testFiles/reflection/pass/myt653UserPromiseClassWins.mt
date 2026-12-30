// MYT-653: a class the program declares named Promise wins over the built-in
// Promise mirror: its members reflect as for any class.
import * from "../../lib/reflect/Class.mt";

class Done { public constructor() { } }

class Promise<T> {
    public T value;
    public constructor(T v) { this.value = v; }
    public function get(): T { return this.value; }
}

class Holder {
    public Promise<Done> p;
    public constructor() { }
}

Class t = Class::forName("Holder").getDeclaredField("p").getType();
print(t.getName() + " closed: " + t.isClosed());
print("methods: " + t.getDeclaredMethods().length + " fields: " + t.getDeclaredFields().length);
print("modifiers: " + t.getModifiers());

// Expected output:
// Promise<Done> closed: true
// methods: 1 fields: 1
// modifiers: 1
