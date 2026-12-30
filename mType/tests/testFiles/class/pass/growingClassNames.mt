// MYT-742: names that grow from parent to child are no sign of a circle.
class EEEEE { public int v = 1; }
class DDDD extends EEEEE { }
class CCC extends DDDD { }
class BB extends CCC { }
class A extends BB { }
class Node { public int n = 2; }
class NodeNode extends Node { }
class NodeNodeNode extends NodeNode { }
class NodeNodeNodeNode extends NodeNodeNode { }
class NodeNodeNodeNodeNode extends NodeNodeNodeNode { }
class NodeNodeNodeNodeNodeNode extends NodeNodeNodeNodeNode { }

interface IEEEEE { function f(): int; }
interface IDDDD extends IEEEEE { }
interface ICCC extends IDDDD { }
interface IBB extends ICCC { }
interface IA extends IBB { }
class Impl implements IA { public function f(): int { return 3; } }

print(new A().v);
print(new NodeNodeNodeNodeNodeNode().n);
IEEEEE e = new Impl();
print(e.f());
