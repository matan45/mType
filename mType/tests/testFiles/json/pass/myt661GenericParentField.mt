// MYT-661: a field typed by a generic parent's parameter is converted with
// the type the extends clause gives it, at any depth.
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";

class Engine {
    public int power;
    public constructor(int power) { this.power = power; }
}

class Holder<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class EngineHolder extends Holder<Engine> {
    public constructor(Engine e) : super(e) { }
}

class Pair<A, B> extends Holder<B> {
    public A first;
    public constructor(A first, B second) : super(second) { this.first = first; }
}

class Car extends Pair<Int, Engine> {
    public constructor(Int n, Engine e) : super(n, e) { }
}

EngineHolder h = Json::deserializeAs("{\"value\": {\"power\": 4}}", "EngineHolder");
print(h.value.power);
Car car = Json::deserializeAs("{\"first\": 3, \"value\": {\"power\": 9}}", "Car");
print(car.first.getValue() + car.value.power);
