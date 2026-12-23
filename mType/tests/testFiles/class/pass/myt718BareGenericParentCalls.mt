// MYT-718: the parent's type arguments apply to a bare call, as to this.m().
class Word {
    private string text;
    public constructor(string text) { this.text = text; }
    public function loud(): string { return text + "!"; }
}

class Holder<T> {
    protected T held;
    public constructor(T held) { this.held = held; }
    public function get(): T { return held; }
    public function put(T next): void { held = next; }
}

class Named<A, B> extends Holder<B> {
    protected A name;
    public constructor(A name, B held) : super(held) { this.name = name; }
    public function getName(): A { return name; }
}

class WordHolder extends Named<Word, Word> {
    public constructor() : super(new Word("n"), new Word("a")) {}
    public function swap(): string {
        string before = get().loud();
        put(new Word("b"));
        return getName().loud() + before + get().loud();
    }
}

class Passing<T> extends Holder<T> {
    public constructor(T held) : super(held) {}
    public function again(): T { put(get()); return get(); }
}

print(new WordHolder().swap());
print(new Passing<Word>(new Word("p")).again().loud());
