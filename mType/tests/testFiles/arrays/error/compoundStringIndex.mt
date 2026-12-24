// A compound assignment checks its index like any other access.
int[] numbers = [1, 2];
int i = 0;
numbers[i++ + "1"] += 5;
