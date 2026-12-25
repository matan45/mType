// MYT-753: neither the arguments nor the use say what T is.
class P {
    public constructor() { }
    public function <T> none(): T? { return null; }
}
class K extends P {
    public constructor() : super() { }
    public function go(): bool { return super.none() == null; }
}
print(new K().go());
