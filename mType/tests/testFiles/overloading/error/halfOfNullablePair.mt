// Two abstract methods that differ in a `?` inside a type argument, and a body
// for one of them.
class Part { public constructor() { } }
class Crate<T> { public constructor() { } }
abstract class Meter {
    public constructor() { }
    public abstract function read(Crate<Part> crate): string;
    public abstract function read(Crate<Part?> crate): string;
}
class HalfMeter extends Meter {
    public constructor() : super() { }
    @Override public function read(Crate<Part?> crate): string { return "open"; }
}
