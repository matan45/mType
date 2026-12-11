// MYT-613: `return <value>;` in a method declared `: void` is a compile error.

class Logger {
    public function log(string message): void {
        print(message);
        return "done";
    }
}

new Logger().log("should not compile");

// Expected error: Cannot return a value from a function with return type 'void'
