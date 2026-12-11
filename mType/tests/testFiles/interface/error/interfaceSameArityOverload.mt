// MYT-581 AC3: two methods with the same name and parameter count in one
// interface are rejected; overloads may differ by arity only.

interface Sink {
    function put(int a): void;
    function put(bool a): void;
}

print("unreachable");

// Expected error: Interface 'Sink' declares method 'put' twice with 1 parameters
