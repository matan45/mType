// MYT-743: as uncaughtDivision, for an operator that does not take the values.
function first(string a, string b): bool { return a < b; }
function largest(int[] numbers, string a, string b): int {
    int largest = 0;
    for (int i = 0; i < numbers.length; i++) {
        if (numbers[i] > largest) { largest = numbers[i]; }
    }
    if (largest > 50 && first(a, b)) { return 0; }
    return largest;
}
int[] numbers = new int[10];
for (int i = 0; i < 200; i++) { numbers[i % 10] = i % 50; largest(numbers, "a", "b"); }
numbers[3] = 99;
print(largest(numbers, "a", "b"));
