// MYT-718 error: the class generated for Calc uses lib/reflect's Proxy. It was
// reported as "Class or interface 'Proxy' not found" at the first parameter.
@Proxyable
interface Calc {
    function add(int a, int b): int;
}

print("unreachable");
