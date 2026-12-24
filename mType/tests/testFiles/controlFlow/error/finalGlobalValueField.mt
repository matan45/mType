value class P { public int x = 0; public constructor() {} }
final P p = new P();
function neverCalled(): void { p.x = 2; }
print(p.x);
