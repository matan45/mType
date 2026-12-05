// MYT-596: the implements-check compares parameter nullability. The interface
// declares `put(T? item)`, so a caller holding the interface may pass null;
// an implementation declaring `put(T item)` cannot take it.

import * from "../../lib/primitives/Int.mt";

interface Sink<T> {
    function put(T? item): void;
}

class StrictSink<T> implements Sink<T> {
    public function put(T item): void { }
}

print("should not compile");

// Expected error: Method 'put' parameter 1 in class 'StrictSink' has type 'T'
// but interface 'Sink<T>' requires the nullable 'T?'
