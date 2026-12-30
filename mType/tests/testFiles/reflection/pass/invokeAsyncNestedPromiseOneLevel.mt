// MYT-647: the invoke promise adopts the body's promise one level only. A
// method declared Promise<Promise<Int>> still gives a Promise<Int> after one
// await, as a direct call does; a JavaScript-style full flatten would give
// the Int.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Nest {
    public constructor() { }

    public function async inner(): Promise<Int> {
        return new Int(5);
    }

    public function async outer(): Promise<Promise<Int>> {
        return this.inner();
    }
}

Object[] none = new Object[0];
Object once = await Class::forName("Nest").getDeclaredMethod("outer", 0).invoke(new Nest(), none);
print("once is Int: " + (once isClassOf Int));
Object twice = await once;
Int t = (Int) twice;
print("twice: " + t.getValue());
Nest n = new Nest();
Promise<Int> d1 = await n.outer();
Int d2 = await d1;
print("direct twice: " + d2.getValue());

// Expected output:
// once is Int: false
// twice: 5
// direct twice: 5
