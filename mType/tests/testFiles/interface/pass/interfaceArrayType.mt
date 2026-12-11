// Test interface array type: an array and a list whose element type is an
// interface, holding different implementations.
// @Script
// MYT-620 (housekeeping): this fixture was not registered in any suite and no
// longer compiled: it imported lib/collections/List.mt (List lives in
// lib/interfaces now) and created `new List<Drawable>()`, which is an
// interface. It builds the list as an ArrayList behind the List interface and
// adds the array form its name promises.

import * from "../../lib/collections/ArrayList.mt";

interface Drawable {
    function draw(): void;
}

class Circle implements Drawable {
    private int radius;

    public constructor(int radius) {
        this.radius = radius;
    }

    public function draw(): void {
        print("Drawing circle with radius: " + this.radius);
    }
}

class Rectangle implements Drawable {
    private int width;
    private int height;

    public constructor(int width, int height) {
        this.width = width;
        this.height = height;
    }

    public function draw(): void {
        print("Drawing rectangle " + this.width + "x" + this.height);
    }
}

// List of interface type
List<Drawable> shapes = new ArrayList<Drawable>();
shapes.add(new Circle(5));
shapes.add(new Rectangle(10, 20));
shapes.add(new Circle(15));

// Draw all shapes
for (int i = 0; i < shapes.size(); i++) {
    Drawable shape = shapes.get(i);
    shape.draw();
}

// Array of interface type
Drawable[] array = [new Rectangle(1, 2), new Circle(3)];
for (Drawable shape : array) {
    shape.draw();
}

// Expected output:
// Drawing circle with radius: 5
// Drawing rectangle 10x20
// Drawing circle with radius: 15
// Drawing rectangle 1x2
// Drawing circle with radius: 3
