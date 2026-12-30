// MYT-655: an element keeps the fields its class inherits (only the class's
// own fields had a column).
class Animal {
    public string name = "none";
}
class Dog extends Animal {
    public int age;
    public constructor(string name, int age) {
        this.name = name;
        this.age = age;
    }
}

Dog[] dogs = new Dog[16];
for (int i = 0; i < 16; i = i + 1) {
    dogs[i] = new Dog("dog" + i, i);
}
print(dogs[5].name + " " + dogs[5].age);
dogs[5].name = "rex";
Dog d = dogs[5];
print(d.name + " " + d.age);

// Expected output:
// dog5 5
// rex 5
