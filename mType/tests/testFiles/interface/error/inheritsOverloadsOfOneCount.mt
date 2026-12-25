// ERROR: f(string) and f(int) differ in the parameter types only, which one
// interface may not declare either.
interface F { function f(string x): string; }
interface G { function f(int x): string; }
interface H extends F, G { }
print(1);
