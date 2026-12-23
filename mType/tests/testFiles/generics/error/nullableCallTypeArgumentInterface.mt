// The result of a call with a nullable type argument is nullable.
class Apple {
    public int grams = 5;
    public constructor() { }
}

interface Echo {
    function <T> back(T value): T;
}

class Tools implements Echo {
    public constructor() { }
    public static function <T> pick(T a): T { return a; }
    public function <T> same(T value): T { return value; }
    public function <T> back(T value): T { return value; }
}

function <T> id(T value): T { return value; }

print("unreachable");
Echo echo = new Tools();
Apple apple = echo.back<Apple?>(null);
print(apple.grams);
