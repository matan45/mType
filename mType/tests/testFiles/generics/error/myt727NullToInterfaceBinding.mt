// MYT-727: null Passed Through An Interface Receiver.
class Apple {
    public int grams = 4;
    public constructor() { }
}

interface Sink<T> { function take(T x): void; }
class Eater implements Sink<Apple> { public function take(Apple x): void { print(x.grams); } }
Sink<Apple> s = new Eater();
print("unreachable");
s.take(null);
