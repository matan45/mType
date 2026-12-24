// An empty literal fits both arrays, and neither is the nearer one.
class Circle { public constructor() { } }
class Square { public constructor() { } }
function count(Circle[] circles): int { return circles.length; }
function count(Square[] squares): int { return squares.length; }

print(count([]));
