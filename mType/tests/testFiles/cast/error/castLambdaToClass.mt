// MYT-744: a cast does not make a lambda a class.
class Zed { public constructor() { } }
Zed zed = (Zed) (n -> n);
