// MYT-608: a typed declaration is always a declaration, so a second one of
// the same name in the same scope is still an error; only an inner scope may
// shadow a name.
function f(): string {
    int a = 1;
    string a = "two";
    return a;
}

print(f());
