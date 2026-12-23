// MYT-727: an async function of `Promise<Apple?>` may return null.
class Apple {
    public int grams = 4;
    public constructor() { }
}

function async find(bool present): Promise<Apple?> {
    if (present) { return new Apple(); }
    return null;
}
function async run(): Promise<void> {
    Apple? none = await find(false);
    print(none == null);
    Apple? one = await find(true);
    if (one != null) { print(one.grams); }
}
await run();
