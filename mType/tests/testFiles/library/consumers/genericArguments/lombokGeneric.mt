// MYT-728: members generated for a generic library class.
LibCrate<Apple> c = new LibCrate<Apple>(new Apple(), null);
int grams = c.getItem().grams;
LibCrate<Apple> d = LibCrate::builder<Apple>().item(new Apple()).note(null).build();
Apple? note = d.getNote();
