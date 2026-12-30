class Animal { public function speak(int times): string { return "..."; } }

function <T extends Animal> talk(T one): string { return one.speak(); }
