// MYT-727: an Awaited Nullable Value Is Checked.
class Apple {
    public int grams = 4;
    public constructor() { }
}

function async find(): Promise<Apple?> { Apple? none = null; return none; }
function async run(): Promise<void> {
    Apple a = await find();
    print(a == null);
}
print("unreachable");
await run();
