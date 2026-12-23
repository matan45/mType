// MYT-734: a Cat was put into a Dog variable.
class Animal { }
class Dog extends Animal { }
class Cat extends Animal { }
Cat[] cats = [new Cat()];
for (Dog d : cats) { print("dog"); }
