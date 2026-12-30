// The call used to run on into the code behind the function: this printed
// "start" until the stack was full.
function f(int n): int {
    for (int i = 0; i < n; i++) { }
}
print("start");
print(f(1));
