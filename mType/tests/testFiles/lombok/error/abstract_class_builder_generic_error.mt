// The same for a generic class, called where it is used.
@Builder
abstract class Holder<T> {
    protected T value;
}

class Apple { }

print("unreachable");
Holder<Apple> h = Holder::builder<Apple>().value(new Apple()).build();
