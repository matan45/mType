// MYT-732: the same dispatch from a loop the JIT compiles.
class Apple { }
class Two<A, B> { }
class Tray<T> { public function weight(Two<T, T> x): int { return 0; } }
class Sub extends Tray<Apple> { public function weight(Two<Apple, Apple> x): int { return 1; } }

function total(Tray<Apple> tray, Two<Apple, Apple> two): int {
    int sum = 0;
    for (int i = 0; i < 20000; i++) {
        sum = sum + tray.weight(two);
    }
    return sum;
}

print(total(new Sub(), new Two<Apple, Apple>()));
print(total(new Tray<Apple>(), new Two<Apple, Apple>()));
