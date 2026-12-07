// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. A store through an array element
// (`boxes[0].count = v`, ARRAY_SET_FIELD) is one too.
class Box {
    public final int count;
    constructor(int count) { this.count = count; }
}
Box[] boxes = [new Box(1), new Box(2)];
boxes[0].count = 5;
print(boxes[0].count);
