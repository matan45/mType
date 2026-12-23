// A primitive converts to its own wrapper only, not on to Object: a single
// f(Object) refuses an int, and so does an overload set that has one.
function f(Object o): string { return "object"; }
function f(string s): string { return "string"; }
print(f(5));
