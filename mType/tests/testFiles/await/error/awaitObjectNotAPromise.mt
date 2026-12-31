// Error: an object of a class that is no promise cannot be awaited.

class Apple {
    public constructor() { }
}

print("not printed");
Apple apple = new Apple();
await apple;
