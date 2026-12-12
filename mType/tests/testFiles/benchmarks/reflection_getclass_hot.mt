// MYT-539: obj.getClass() on objects of three classes. Medians are recorded
// in docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// Path: getClass() with no script body -> NativeObjectMethods::tryInvoke ->
// ScriptAPI::getClass, which calls Class.forName (a nested call into the VM,
// the __reflect_forName native and a new Class wrapper) for every call.
// lib/Object.mt is deliberately not imported: its getClass() body returns a
// string and would replace the native path (MYT-547).

import * from "../lib/reflect/Class.mt";

class Shape {
    public constructor() {}
}

class Circle extends Shape {
    public constructor() {}
}

class Square extends Shape {
    public constructor() {}
}

Shape[] objs = new Shape[3];
objs[0] = new Shape();
objs[1] = new Circle();
objs[2] = new Square();

int shapeHandle = Class::forName("Shape").getNativeHandle();
int circleHandle = Class::forName("Circle").getNativeHandle();
int squareHandle = Class::forName("Square").getNativeHandle();

int N = 450000;
int shapes = 0;
int circles = 0;
int squares = 0;
for (int i = 0; i < N; i = i + 1) {
    int handle = objs[i % 3].getClass().getNativeHandle();
    if (handle == shapeHandle) {
        shapes = shapes + 1;
    } else if (handle == circleHandle) {
        circles = circles + 1;
    } else if (handle == squareHandle) {
        squares = squares + 1;
    }
}

print("reflection_getclass_hot shapes=" + shapes + " circles=" + circles + " squares=" + squares);
