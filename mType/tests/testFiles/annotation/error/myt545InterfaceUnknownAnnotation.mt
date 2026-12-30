// Error: MYT-545 — an interface annotation is validated like a class one:
// an undeclared annotation is rejected.
@Nope
interface Plain {
    function run(): void;
}

print("unreachable");
