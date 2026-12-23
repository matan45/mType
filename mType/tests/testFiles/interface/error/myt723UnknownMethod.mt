// MYT-723: only Object's methods are added to an interface receiver.
interface Named { function name(): string; }
class Pet implements Named { public function name(): string { return "rex"; } }
Named pet = new Pet();
pet.nope();
