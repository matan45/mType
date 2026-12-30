// MYT-738: a string is not an array index. The address of the text was used.
int[] numbers = [1, 2, 3];
print(numbers["1"]);
