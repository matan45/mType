// MYT-752: neither the arguments nor the use say what T is.
class Maker {
    public constructor() { }
    public function <T> none(): T? { return null; }
}
print(new Maker().none() == null);
