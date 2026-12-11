// MYT-581 AC4: the functional-interface rule is unchanged. An interface with
// two overloads of one name has two signatures, so a lambda cannot be
// assigned to it.

interface Op {
    function run(): int;
    function run(int x): int;
}

Op o = () -> 1;
print(o.run());

// Expected error: Cannot assign lambda to non-functional interface 'Op'
