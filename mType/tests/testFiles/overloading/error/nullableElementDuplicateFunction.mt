// ERROR: f(A[][]) and f(A?[]?[]) are one function.
class A { public constructor() { } }
function f(A[][] x): string { return "A[][]"; }
function f(A?[]?[] x): string { return "A?[]?[]"; }
