// MYT-652 helper (imported by proxyImportedInterface.mt, not a test itself):
// a @Proxyable interface in its own file.
@Proxyable
interface ImpGreeter {
    function greet(string name): string;
    function count(): int;
}
