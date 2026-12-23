// MYT-735: a conditional expression with a null arm is nullable.
bool c = true;
int[] row = c ? null : [1, 2];
print(row.length);
