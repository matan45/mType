// MYT-751: Kid gets a constructor that calls Base(), which is private.
class Base { private constructor() { print("B"); } }
class Kid extends Base { }
new Kid();
