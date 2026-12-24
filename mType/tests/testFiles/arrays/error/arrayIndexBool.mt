// MYT-738: a bool is not an array index; numbers[true] was numbers[1].
int[] numbers = [1, 2, 3];
numbers[true]++;
