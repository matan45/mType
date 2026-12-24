final int limit = 1;
function neverCalled(): void { limit = 2; }
print(limit);
