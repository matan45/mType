// LibHolder needs an argument, LibTray does not.
class Kept extends LibHolder<Apple> { public constructor() : super(new Apple()) { } }
class Given extends Kept { }
class Tray extends LibTray<Apple> { }
class Late extends LibHolder<Apple> {
    public constructor(Apple a) : super(a) { }
    public constructor() { this(new Apple()); }
}
// Beside a constructor that is written, @Data generates none that skips it.
@Data
class Named extends LibHolder<Apple> {
    private final int size;
    public constructor(Apple a, int size) : super(a) { this.size = size; }
}
int size = new Named(new Apple(), 3).getSize();
