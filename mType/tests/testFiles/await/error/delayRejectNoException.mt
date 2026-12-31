// Error: a promise is rejected with an exception.

class NoException {
    public constructor() { }
}

print("not printed");
await delayReject(1, new NoException());
