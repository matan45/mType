// MYT-633: postfix and prefix values read in hot loops, so the JIT and OSR
// compile the forms that keep a value: the copy made before the store
// (locals, statics) and the compiler temporaries (fields, array elements).

class Acc {
    public int n = 0;
    public static int s = 0;
}

function countDown(int n): int {
    int steps = 0;
    while (n-- > 0) {
        steps++;
    }
    return steps * 1000 + n;
}

int[] data = new int[1000];
for (int i = 0; i < 1000; i++) {
    data[i] = i;
}

int total = 0;
for (int round = 0; round < 200; round++) {
    int idx = 0;
    while (idx < 1000) {
        total = total + data[idx++];
    }
}
print("indexed sum " + total);

int[] counts = new int[10];
int post = 0;
for (int k = 0; k < 100000; k++) {
    post = post + counts[k % 10]++;
}
print("element post " + post + " " + counts[3]);

Acc acc = new Acc();
int fieldSum = 0;
for (int k = 0; k < 100000; k++) {
    fieldSum = fieldSum + acc.n++;
}
print("field post " + fieldSum + " " + acc.n);

int staticSum = 0;
for (int k = 0; k < 100000; k++) {
    staticSum = staticSum + --Acc::s;
}
print("static pre dec " + staticSum + " " + Acc::s);

int local = 0;
int localSum = 0;
for (int k = 0; k < 100000; k++) {
    localSum = localSum + local--;
}
print("local post dec " + localSum + " " + local);

int down = 0;
for (int k = 0; k < 2000; k++) {
    down = countDown(5);
}
print("countdown " + down);

// Expected output:
// indexed sum 99900000
// element post 499950000 10000
// field post 4999950000 100000
// static pre dec -5000050000 -100000
// local post dec -4999950000 -100000
// countdown 4999
