// A sign or an increment after `+` or `-` belongs to the operand behind it.
// `a + ++b` ran as `a++ + b`, and `a - -1` did not compile. The joined form
// with nothing behind it (`a + +;`, see spacedOperators.mt) still steps `a`.
int a = 10;
int b = 1;
print(a - -1);
print(a - -b);
print((a - -1) * 2);
int c = a + ++b;
print(c + " " + a + " " + b);
int d = a - --b;
print(d + " " + a + " " + b);
print(a - - - b);
print(a - -(b + 1));
print(1.5 - -0.5);
a - -;
print(a);

function hot(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) { sum = sum - -i - -1; }
    return sum;
}
print(hot(3000));
