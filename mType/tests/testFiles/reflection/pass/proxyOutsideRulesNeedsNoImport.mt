// MYT-718: @Proxyable on an interface outside version 1 generates no class,
// so lib/reflect/Proxy.mt is not needed.
@Proxyable
interface Repo<T> {
    function get(int id): T;
}

print("no proxy class");
