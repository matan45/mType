// MYT-595: parent-interface signatures are checked with generic arguments
// substituted through `extends`. FruitSink extends Sink<Apple>, so put(T item)
// becomes put(Apple item). BadSink declares put(Pear item), which is a
// parameter-type mismatch against Sink<Apple>.

class Apple {}
class Pear {}

interface Sink<T> {
    function put(T item): void;
}

interface FruitSink extends Sink<Apple> {
    function flush(): void;
}

class BadSink implements FruitSink {
    public constructor() {}
    public function put(Pear item): void {}
    public function flush(): void {}
}

print("unreachable");

// Expected error: Method 'put' parameter 1 in class 'BadSink' has type 'Pear' but interface 'Sink<Apple>' requires 'Apple' (via 'FruitSink')
