// MYT-650: hashCode, equals and toString on classes that declare none, so every
// call runs the native Object method after the lookup for its bytecode misses.
// That lookup scanned every compiled function per call, so its cost grew with
// the size of the program; it is an index now. object_native_methods_hot.mt and
// object_native_methods_filler_hot.mt differ only by a class of 300 one-line
// methods, and should take the same time. Medians are recorded in
// docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// The classes hold a string: an int-only class gets synthesized equals and
// hashCode (MYT-274) and would not take the native path.

class Shape {
    public string tag;
    public constructor(string tag) { this.tag = tag; }
}

class Circle extends Shape {
    public constructor(string tag) : super(tag) {}
}

Shape[] objs = new Shape[3];
objs[0] = new Shape("s");
objs[1] = new Circle("c");
objs[2] = new Shape("t");

int N = 450000;
int stable = 0;
int same = 0;
int texts = 0;
for (int i = 0; i < N; i = i + 1) {
    Shape s = objs[i % 3];
    if (s.hashCode() != 0 || s.hashCode() == 0) {
        stable = stable + 1;
    }
    if (s.equals(objs[0])) {
        same = same + 1;
    }
    if (i % 8 == 0) {
        if (s.toString() != "") {
            texts = texts + 1;
        }
    }
}

print("object_native_methods_hot stable=" + stable + " same=" + same + " texts=" + texts);
