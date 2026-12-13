// MYT-539: obj.getClass() on objects of three classes. Medians are recorded
// in docs/bench-baseline.md. TARGET: ~1-5s JIT-on and --no-jit.
// Path: getClass() with no script body -> NativeObjectMethods::tryInvoke ->
// ScriptAPI::getClass, which resolves the class in the reflection core and
// returns its canonical Class (MYT-543; before, a nested Class.forName call and
// a new wrapper per call). MYT-543 also moved the comparison from
// getNativeHandle() to == on the Class objects.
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

Class shapeClass = Class::forName("Shape");
Class circleClass = Class::forName("Circle");
Class squareClass = Class::forName("Square");

int N = 450000;
int shapes = 0;
int circles = 0;
int squares = 0;
for (int i = 0; i < N; i = i + 1) {
    Class cls = objs[i % 3].getClass();
    if (cls == shapeClass) {
        shapes = shapes + 1;
    } else if (cls == circleClass) {
        circles = circles + 1;
    } else if (cls == squareClass) {
        squares = squares + 1;
    }
}

print("reflection_getclass_hot shapes=" + shapes + " circles=" + circles + " squares=" + squares);
