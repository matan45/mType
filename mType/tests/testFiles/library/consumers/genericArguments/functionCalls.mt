// MYT-744
int grams = libGrams(new Apple()) + libGrow(n -> new Apple());
Apple same = libSame<Apple>(new Apple());
int[] numbers = libSame<int[]>([1]);
libPut<Apple>(new LibHolder<Apple>(same), new Apple());
