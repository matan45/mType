// MYT-742: the check stopped 20 levels up, so this class compiled without the
// method that Far0 asks for and the call failed at run time.
interface Far0 { function top(): int; }
interface Far1 extends Far0 { }
interface Far2 extends Far1 { }
interface Far3 extends Far2 { }
interface Far4 extends Far3 { }
interface Far5 extends Far4 { }
interface Far6 extends Far5 { }
interface Far7 extends Far6 { }
interface Far8 extends Far7 { }
interface Far9 extends Far8 { }
interface Far10 extends Far9 { }
interface Far11 extends Far10 { }
interface Far12 extends Far11 { }
interface Far13 extends Far12 { }
interface Far14 extends Far13 { }
interface Far15 extends Far14 { }
interface Far16 extends Far15 { }
interface Far17 extends Far16 { }
interface Far18 extends Far17 { }
interface Far19 extends Far18 { }
interface Far20 extends Far19 { }
interface Far21 extends Far20 { }
interface Far22 extends Far21 { }
interface Far23 extends Far22 { }
interface Far24 extends Far23 { }
interface Far25 extends Far24 { }
interface Far26 extends Far25 { }
interface Far27 extends Far26 { }
interface Far28 extends Far27 { }
interface Far29 extends Far28 { }
interface Far30 extends Far29 { }
interface Far31 extends Far30 { }
interface Far32 extends Far31 { }
interface Far33 extends Far32 { }
interface Far34 extends Far33 { }
interface Far35 extends Far34 { }
interface Far36 extends Far35 { }
interface Far37 extends Far36 { }
interface Far38 extends Far37 { }
interface Far39 extends Far38 { }
interface Far40 extends Far39 { }
class Leaf implements Far40 { }
Far0 leaf = new Leaf();
print(leaf.top());
