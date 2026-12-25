// MYT-748: names that are known where a field, a parameter or a constructor
// uses them: a class or interface declared further down, the type parameters of
// the class, a Promise, `object` and `Object`, a class of an imported file.
import * from "../../lib/primitives/Int.mt";

class Station<T> {
    public Later later;
    public Later[] many = new Later[2];
    public Shape? shape;
    public T? value;
    public Promise<Int>? pending;
    public object? anything;
    public Object? any;
    public static Later? shared = null;

    public constructor(Later later, T? value) {
        this.later = later;
        this.value = value;
    }
}

interface Shape {
    function draw(Later on): string;
}

class Later implements Shape {
    public int n;
    public constructor(int n) { this.n = n; }
    @Override
    public function draw(Later on): string { return "later " + on.n; }
}

Station<Int> station = new Station<Int>(new Later(4), 5);
station.shape = station.later;
station.many[0] = new Later(6);
station.many[1] = station.later;
Station::shared = station.many[0];
station.any = station.later;
print(station.shape?.draw(station.many[0]));
print(station.value);
print(station.pending == null);
print(station.any isClassOf Later);
print(Station::shared?.n);
print(station.many.length);

// Expected output:
// later 6
// 5
// true
// true
// 6
// 2
