// MYT-723: toString() on an interface receiver is a string.
interface Named { function name(): string; }
class Pet implements Named { public function name(): string { return "rex"; } }
Named pet = new Pet();
int size = pet.toString();
