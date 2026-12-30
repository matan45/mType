// MYT-744: an Object that holds a lambda is no other interface than the lambda's.
interface Num { function run(int n): int; }
interface Printer { function show(int page): int; }

Num num = n -> n + 1;
Object held = num;
Printer printer = (Printer) held;
print(printer.show(1));
