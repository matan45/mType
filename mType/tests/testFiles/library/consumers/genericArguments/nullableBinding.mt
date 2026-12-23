// MYT-727: null through a library class bound to a nullable type.
LibHolder<Apple?> h = new LibHolder<Apple?>(null);
h.set(null);
h.set(new Apple());
h.value = null;
Apple? a = h.get();
if (a != null) { int grams = a.grams; }
