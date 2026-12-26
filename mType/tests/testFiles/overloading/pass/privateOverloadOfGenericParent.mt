// MYT-750: Bin<U> has a private put(U) beside its put(Apple). In a class that
// extends Bin<Apple> both read put(Apple): calls run the one they may.
class Apple { public constructor() { } }
class RedApple extends Apple { public constructor() : super() { } }

interface Sink<T> { function put(T x): string; }
class Top<T> {
    public constructor() { }
    public function put(T x): string { return "Top"; }
}
class Bin<U> extends Top<Apple> {
    public constructor() : super() { }
    private function put(U x): string { return "private"; }
    @Override public function put(Apple x): string { return "public"; }
    public function own(U x): string { return put(x); }
}
class AppleBin extends Bin<Apple> implements Sink<Apple> { public constructor() : super() { } }
class RedBin extends Bin<RedApple> { public constructor() : super() { } }

Top<Apple> apples = new AppleBin();
Top<Apple> reds = new RedBin();
Sink<Apple> sink = new AppleBin();
print(apples.put(new Apple()) + " " + reds.put(new RedApple()) + " " + sink.put(new Apple()));
print(new AppleBin().put(new Apple()) + " " + new RedBin().put(new RedApple()));
print(new RedBin().own(new RedApple()));

int found = 0;
for (int i = 0; i < 300; i++) {
    if (apples.put(new RedApple()) == "public" && sink.put(new RedApple()) == "public") { found++; }
}
print(found);
