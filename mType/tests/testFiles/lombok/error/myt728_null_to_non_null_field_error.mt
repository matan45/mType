// MYT-728: only a nullable field takes null.
class Apple {
    public int grams = 4;
    public constructor() { }
}

@AllArgsConstructor
class Crate<T> { public Apple a; public T? b; }
print("unreachable");
print(new Crate<Apple>(null, null).a == null);
