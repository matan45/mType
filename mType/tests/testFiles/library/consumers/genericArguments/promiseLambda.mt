// MYT-744: a lambda passed to a library method returns the promise itself.
LibShop shop = new LibShop();
Promise<Apple> direct = shop.order(n -> shop.fetch(n));
Promise<Apple> waits = shop.order(async n -> new Apple());
