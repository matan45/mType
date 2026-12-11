// MYT-613: `return <value>;` in a function declared `: void` is a compile
// error. It compiled, and the value was dropped; only using such a call's
// value was an error (MYT-612).

function log(string message): void {
    print(message);
    return 5;
}

log("should not compile");

// Expected error: Cannot return a value from a function with return type 'void'
