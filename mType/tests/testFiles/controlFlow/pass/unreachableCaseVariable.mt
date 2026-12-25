// A case sees the variables that the cases before it declare, also those behind
// a return: they are known there and have no value yet.
function pick(int k): int {
    switch (k) {
        case 1:
            return 10;
            int x = 5;
        case 2:
            x = 6;
            return x;
        default:
            return 2;
    }
}

// What never runs assigns nothing: b stays non-null in the loop.
class Box {
    public int value = 4;
    public constructor() { }
}

function open(Box? b): int {
    if (b == null) {
        return 0;
        b = null;
    }
    while (true) {
        int r = b.value;
        return r;
        b = null;
    }
}

int sum = 0;
for (int i = 0; i < 3000; i++) {
    sum = sum + pick(i % 3 + 1) + open(new Box());
}
print(sum);
print(open(null));
