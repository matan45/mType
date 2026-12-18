// MYT-556 (host test, ReflectionTestSuite_Discovery.cpp): the library the
// discovery consumer loads, built with its sources removed. It imports
// nothing, so the library holds these types only.
annotation Shape {
}

interface Measured {
    function size(): int;
}

@Shape
class Circle implements Measured {
    public constructor() { }

    public function size(): int {
        return 3;
    }
}

@Shape
class Square implements Measured {
    public constructor() { }

    public function size(): int {
        return 4;
    }
}

class Helper {
    public constructor() { }
}
